/* One-bit I/Q behind the 117.3 kHz filter to 31250 complex samples/s.

   Input is MISO (bit 0) and BUSY (bit 1) sampled at 5 MS/s, four samples to a
   byte, first sample in the low bits. Each I and Q is a majority vote over 20
   samples, followed by a mixer for the tuning offset and a third-order CIC that
   decimates by eight. */
#ifndef SX1262_NARROW_H
#define SX1262_NARROW_H
#include <stdint.h>

#define SX_NARROW_PIN_HZ 5000000u
#define SX_NARROW_RATE   31250u
#define SX_NARROW_OFFSET (-15625)        /* 1/16 of the sign-bit rate */
enum { SX_NARROW_BYTES = 40 };           /* input bytes per output sample */

typedef struct {
    int16_t votes[256];
    int32_t sum[2][3], comb[2][3];
    unsigned phase;
} sx_narrow_t;

void sx_narrow_init(sx_narrow_t *s);
void sx_narrow_reset(sx_narrow_t *s);    /* call after a gap in the stream */
void sx_narrow_block(sx_narrow_t *s, const uint8_t *pins, int16_t *iq, unsigned pairs);
#endif
