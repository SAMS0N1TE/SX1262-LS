/* The sign output behind the 117.3 kHz filter as 31250 complex samples a second.

   Photograph MISO (bit 0) and BUSY (bit 1) 5000000 times a second, four to a
   byte, the first in the low bits. Twenty photographs vote for each I and Q, a
   mixer takes the tuning offset out and a third-order CIC keeps one in eight. */
#ifndef SX1262_NARROW_H
#define SX1262_NARROW_H
#include <stdint.h>

#define SX_NARROW_PHOTOS 5000000u
#define SX_NARROW_RATE   31250u
#define SX_NARROW_OFFSET (-15625)        /* a sixteenth of the sign rate */
enum { SX_NARROW_BYTES = 40 };           /* in for each pair out */

typedef struct {
    int16_t votes[256];
    int32_t sum[2][3], comb[2][3];
    unsigned phase;
} sx_narrow_t;

void sx_narrow_init(sx_narrow_t *s);
void sx_narrow_reset(sx_narrow_t *s);    /* a gap in the stream */
void sx_narrow_block(sx_narrow_t *s, const uint8_t *photos, int16_t *iq, unsigned pairs);
#endif
