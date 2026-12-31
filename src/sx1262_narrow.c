/* See sx1262_narrow.h. */
#include "sx1262_narrow.h"
#include "sx1262_wide.h"
#include <string.h>

void sx_narrow_reset(sx_narrow_t *s)
{
    memset(s->sum, 0, sizeof s->sum);
    memset(s->comb, 0, sizeof s->comb);
    s->phase = 0;
}

void sx_narrow_init(sx_narrow_t *s)
{
    sx_sign_votes(s->votes);
    sx_narrow_reset(s);
}

void sx_narrow_block(sx_narrow_t *s, const uint8_t *p, int16_t *out, unsigned pairs)
{
    static const int16_t cosine[16] = { 256, 237, 181, 98, 0, -98, -181, -237,
                                        -256, -237, -181, -98, 0, 98, 181, 237 };
    unsigned phase = s->phase;
    for (; pairs--; out += 2) {
        for (unsigned k = 0; k < 8; k++, p += 5) {
            const int packed = s->votes[p[0]] + s->votes[p[1]] + s->votes[p[2]] + s->votes[p[3]] + s->votes[p[4]];
            const int i = (int8_t)packed, q = (packed - i) >> 8;
            const int c = cosine[phase], n = cosine[(phase + 12) & 15];
            phase = (phase + 1) & 15;
            const int mixed[2] = { i * c + q * n, q * c - i * n };
            for (unsigned a = 0; a < 2; a++) {
                int32_t *sum = s->sum[a];
                /* Integrator overflow cancels in the comb stages. */
                sum[0] = (int32_t)((uint32_t)sum[0] + (uint32_t)mixed[a]);
                sum[1] = (int32_t)((uint32_t)sum[1] + (uint32_t)sum[0]);
                sum[2] = (int32_t)((uint32_t)sum[2] + (uint32_t)sum[1]);
            }
        }
        for (unsigned a = 0; a < 2; a++) {
            int32_t v = s->sum[a][2];
            for (unsigned j = 0; j < 3; j++) {
                const int32_t old = s->comb[a][j];
                s->comb[a][j] = v;
                v = (int32_t)((uint32_t)v - (uint32_t)old);
            }
            out[a] = (int16_t)(v >> 7);
        }
    }
    s->phase = phase;
}
