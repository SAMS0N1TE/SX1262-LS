/* sx1262_freq.c: frequency within a few Hz, continuous phase, constant envelope only. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "check.h"
#include "sx1262_freq.h"

#define TURN 6.283185307179586
static int8_t iq[2 * 32768];
static int16_t v[100000];

int main(void)
{
    const char *why;
    static const struct { uint32_t rate; double hz; } T[] = { { 4800, 437.5 }, { 19200, -3000 }, { 125000, 40000 }, { 125000, 1 }, { 250000, -59000 } };
    for (unsigned t = 0; t < sizeof T / sizeof T[0]; t++) {
        const size_t n = T[t].rate / 10;
        for (size_t i = 0; i < n; i++) {
            const double a = TURN * T[t].hz * (double)i / T[t].rate;
            iq[2 * i] = (int8_t)lrint(110 * cos(a)); iq[2 * i + 1] = (int8_t)lrint(110 * sin(a));
        }
        const size_t m = sx_freq_from_iq8(iq, n, T[t].rate, v, 100000, &why);
        CHECK(!why && m >= 4990 && m <= 5000);
        double sum = 0;
        for (size_t i = 0; i < m; i++) sum += v[i];
        CHECK(fabs(sum / (double)m * SX_FREQ_HZ - T[t].hz) < 0.5);
    }
    /* 9600 baud, 4.8 kHz: every bit on its side, at its deviation. */
    static const uint8_t bits[] = { 0xAA, 0x55, 0xF0, 0x0F, 0x93, 0x0B, 0x51, 0xDE };
    double phase = 0;
    for (int i = 0; i < 64 * 8; i++) {
        iq[2 * i] = (int8_t)lrint(110 * cos(phase)); iq[2 * i + 1] = (int8_t)lrint(110 * sin(phase));
        phase += TURN * (bits[i / 64] >> (7 - i / 8 % 8) & 1 ? 4800 : -4800) / 76800;
    }
    const size_t m = sx_freq_from_iq8(iq, 64 * 8, 76800, v, 100000, &why);
    CHECK(m && !why);
    for (int b = 0; b < 64; b++) {
        const double hz = v[(size_t)((b + 0.5) * SX_FREQ_RATE / 9600)] * (double)SX_FREQ_HZ;
        CHECK((hz > 0) == (bits[b / 8] >> (7 - b % 8) & 1) && fabs(fabs(hz) - 4800) < 700);
    }
    /* Everything else is refused with its reason. */
    for (int i = 0; i < 4000; i++) { iq[2 * i] = (int8_t)(i / 40 % 2 ? 100 : 0); iq[2 * i + 1] = 0; }
    CHECK(!sx_freq_from_iq8(iq, 4000, 19200, v, 100000, &why) && strstr(why, "steady level"));
    for (int i = 0; i < 4000; i++) { const double a = TURN * 70000 * i / 250000; iq[2 * i] = (int8_t)(100 * cos(a)); iq[2 * i + 1] = (int8_t)(100 * sin(a)); }
    CHECK(!sx_freq_from_iq8(iq, 4000, 250000, v, 100000, &why) && strstr(why, "wider"));
    memset(iq, 0, sizeof iq);
    CHECK(!sx_freq_from_iq8(iq, 4000, 125000, v, 100000, &why) && strstr(why, "no samples"));
    CHECK(!sx_freq_from_iq8(iq, 4000, 4000, v, 100000, NULL));
    for (int i = 500; i < 2500; i++) iq[2 * i] = 48;            /* quiet at both ends is padding */
    CHECK(sx_freq_from_iq8(iq, 4000, 125000, v, 100000, &why) == 800 && !why);
    /* The register writes. */
    static const uint8_t middle[] = { 0x0D, 0x06, 0xA4, 0x01, 0x00, 0x00 };
    uint8_t w[6];
    sx_freq_write(w, 0); CHECK(!memcmp(w, middle, sizeof w));
    for (int k = -SX_FREQ_MAX; k <= SX_FREQ_MAX; k += 100) {
        sx_freq_write(w, (int16_t)k);
        const double hz = (w[3] << 16 | w[4] << 8 | w[5]) * 32e6 / 33554432.0 - SX_FREQ_CENTRE;
        CHECK(fabs(hz - k * SX_FREQ_HZ) < 1.5);
    }
    sx_freq_keep(w, 0); CHECK(w[2] == 0xBB && w[3] == 192);
    sx_freq_keep(w, 1024); CHECK(w[3] == 192);
    puts("freq: ok");
    return 0;
}
