/* See sx1262_freq.h. */
#include "sx1262_freq.h"
#include <math.h>

size_t sx_freq_from_iq8(const int8_t *iq, size_t pairs, uint32_t rate, int16_t *out, size_t cap, const char **why)
{
    static const char *const REFUSED[] = { "no samples", "this radio sends a steady level only: FSK, GFSK or FM, not on/off or AM",
                                           "wider than this radio sends (60 kHz to either side)" };
    const char *unused;
    if (!why) why = &unused;
    *why = REFUSED[0];
    if (!iq || !out || pairs < 2 || rate < 4800 || rate > 1000000) return 0;
    /* Zeros at both ends are padding. */
    size_t first = 0, last = pairs;
    while (first < last && !iq[2 * first] && !iq[2 * first + 1]) first++;
    while (last > first && !iq[2 * last - 2] && !iq[2 * last - 1]) last--;
    if (last - first < 2) return 0;
    int least = INT32_MAX, most = 0;
    for (size_t i = first; i < last; i++) {
        const int p = iq[2 * i] * iq[2 * i] + iq[2 * i + 1] * iq[2 * i + 1];
        if (p < least) least = p;
        if (p > most) most = p;
    }
    /* 2 dB of level, or the steps small samples are rounded to. */
    const float lo = sqrtf((float)least), hi = sqrtf((float)most);
    *why = REFUSED[1];
    if (lo < hi * 0.79f && hi - lo > 2) return 0;
    *why = REFUSED[2];
    const double each = (double)rate / SX_FREQ_RATE, turn = 6.283185307179586;
    size_t m = (size_t)((double)(last - first) / each), at = first;
    if (m > cap) m = cap;
    double phase = 0, before = 0, step = 0;      /* phase of sample `at`, and what the next one adds */
    double carry = 0;
    for (size_t k = 0; k < m; k++) {
        const double p = first + (k + 1) * each;
        for (;;) {
            if (at + 1 < last) {
                const float x = iq[2 * at], y = iq[2 * at + 1], nx = iq[2 * at + 2], ny = iq[2 * at + 3];
                step = atan2f(x * ny - y * nx, x * nx + y * ny);
            }
            if ((double)at + 1 > p) break;
            phase += step; at++;
        }
        const double now = phase + (p - (double)at) * step;
        /* What rounding leaves over goes into the next one: the phase stays right. */
        const double want = (now - before) / turn * SX_FREQ_RATE / SX_FREQ_HZ + carry;
        before = now;
        const double v = rint(want);
        if (fabs(v) > SX_FREQ_MAX) return 0;
        carry = want - v;
        out[k] = (int16_t)v;
    }
    if (!m) *why = REFUSED[0]; else *why = NULL;
    return m;
}

/* One step of the synthesizer is 32 MHz / 2^25, so 2 Hz is 2.097 of them. */
void sx_freq_write(uint8_t spi[6], int16_t value)
{
    const uint32_t step = (uint32_t)(65536 + (value * 68719 >> 15));
    spi[0] = 0x0D; spi[1] = 0x06; spi[2] = 0xA4;
    spi[3] = (uint8_t)(step >> 16); spi[4] = (uint8_t)(step >> 8); spi[5] = (uint8_t)step;
}

void sx_freq_keep(uint8_t spi[4], uint32_t values_sent)
{
    spi[0] = 0x0D; spi[1] = 0x06; spi[2] = 0xBB;
    spi[3] = (uint8_t)(values_sent / 4 - 64);
}
