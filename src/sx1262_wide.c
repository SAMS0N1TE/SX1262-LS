/* See sx1262_wide.h. */
#include "sx1262_wide.h"
#include <math.h>
#include <string.h>

void sx_wide_reset(sx_wide_t *s)
{
    memset(s->hist, 0, sizeof(s->hist));
    memset(s->late, 0, sizeof(s->late));
    memset(s->power, 0, sizeof(s->power));
    memset(s->last, 0, sizeof(s->last));
    s->sum = 0;
    s->at = s->phase = s->look = 0;
    s->glide = 32 * 1024;
}

void sx_sign_votes(int16_t votes[256])
{
    for (unsigned b = 0; b < 256; b++) {
        int i = 0, q = 0;
        for (unsigned k = 0; k < 8; k += 2) {
            const int sign = b >> k & 1 ? 1 : -1;
            if (b >> k & 2) i += sign; else q += sign;
        }
        votes[b] = (int16_t)(q * 256 + i);
    }
}

void sx_wide_init(sx_wide_t *s)
{
    sx_sign_votes(s->votes);
    for (unsigned k = 0; k < SX_WIDE_GAINS; k++) {
        const float share = (k + 0.5f) * (float)(1u << SX_WIDE_GAIN_SHIFT) / (SX_WIDE_LOOK * SX_WIDE_FULL);
        float left = 1 - share, snr = share - SX_WIDE_NOISE;
        if (left < 0.01f) left = 0.01f;
        snr = snr > 0 ? snr / left : 0;
        if (snr > 100) snr = 100;
        s->gain[k] = (uint16_t)(1024 * sqrtf(1 + snr));
    }
    sx_wide_reset(s);
}

void sx_wide_block(sx_wide_t *s, const uint8_t *p, int16_t *out, unsigned pairs)
{
    /* Hamming low-pass at 500 kS/s, flat to 50 kHz, -6 dB at 61 kHz; one half, sum 8192 in all. */
    static const int16_t half[SX_WIDE_TAPS / 2] = {
        -6, -7, -5, 1, 9, 13, 11, -1, -18, -29, -25, 0, 34, 59, 52, 7,
        -59, -107, -99, -22, 95, 188, 187, 60, -156, -351, -389, -168, 321, 969, 1581, 1951
    };
    static const int16_t cosine[8] = { 256, 181, 0, -181, -256, -181, 0, 181 };
    const int16_t *votes = s->votes;
    unsigned at = s->at, phase = s->phase;
    for (; pairs--; out += 2) {
        for (unsigned d = 0; d < SX_WIDE_DEC; d++, p += SX_WIDE_BYTES) {
            const int packed = votes[p[0]] + votes[p[1]] + votes[p[2]] + votes[p[3]] + votes[p[4]];
            const int in = (int8_t)packed, qn = (packed - in) >> 8;
            const int i = 28 * s->last[0][0] - s->last[1][0] - in, q = 28 * s->last[0][1] - s->last[1][1] - qn;
            s->last[1][0] = s->last[0][0]; s->last[1][1] = s->last[0][1];
            s->last[0][0] = in; s->last[0][1] = qn;
            const int c = cosine[phase], n = cosine[(phase + 6) & 7];
            phase = (phase + 1) & 7;
            s->hist[0][at] = s->hist[0][at + SX_WIDE_TAPS] = (int16_t)((i * c + q * n) >> 5);
            s->hist[1][at] = s->hist[1][at + SX_WIDE_TAPS] = (int16_t)((q * c - i * n) >> 5);
            at = (at + 1) & (SX_WIDE_TAPS - 1);
        }
        int32_t z[2];
        for (unsigned a = 0; a < 2; a++) {
            const int16_t *x = s->hist[a] + at, *y = x + SX_WIDE_TAPS - 1;
            int32_t v = 0;
            for (unsigned k = 0; k < SX_WIDE_TAPS / 2; k++) v += half[k] * (*x++ + *y--);
            v >>= 11;
            z[a] = v > 23000 ? 23000 : v < -23000 ? -23000 : v;
        }
        const unsigned now = s->look, mid = (now + SX_WIDE_LOOK / 2) & (SX_WIDE_LOOK - 1);
        const uint32_t power = (uint32_t)(z[0] * z[0]) + (uint32_t)(z[1] * z[1]);
        /* Eighths, so the sum of eight fits. */
        s->sum += (power >> 3) - s->power[now];
        s->power[now] = power >> 3;
        s->late[now][0] = (int16_t)z[0]; s->late[now][1] = (int16_t)z[1];
        s->look = (now + 1) & (SX_WIDE_LOOK - 1);
        unsigned k = s->sum >> (SX_WIDE_GAIN_SHIFT - 3);
        if (k >= SX_WIDE_GAINS) k = SX_WIDE_GAINS - 1;
        const uint32_t to = 32u * s->gain[k], from = s->glide;
        if (to > (from < 32 * 1280 ? 2 : 4) * from || 4 * to < from) s->glide = to;
        else s->glide = from - from / 32 + to / 32;
        const int32_t g = (int32_t)(s->glide / 32);
        for (unsigned a = 0; a < 2; a++) {
            const int32_t v = (s->late[mid][a] * g) >> 13;
            out[a] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        }
    }
    s->at = at; s->phase = phase;
}
