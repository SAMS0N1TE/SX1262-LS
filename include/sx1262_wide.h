/* The sign output behind the 467 kHz filter as 125000 complex samples a second.

   Behind the 467 kHz filter the signs change 1000000 times a second. Photograph
   MISO (bit 0) and BUSY (bit 1) 10000000 times a second, four to a byte, the
   first in the low bits. Five bytes vote for one pair at 500000 S/s, a
   mixer takes out the tuning offset (a sixteenth of the sign rate: the
   limiter's harmonics miss the middle 76 kHz of the channel) and a FIR
   keeps one pair in four. Ahead of the mixer three taps lift the 0.5 dB the
   vote loses at the far edge: the next step would make 8 dB of it.

   Then the limiter is undone. Its output power never changes, so the part
   of it that lands in the channel is the signal's share of what the filter
   holds: a quarter for noise alone, all of it for a clean signal. That
   share gives the signal to noise ratio, and the ratio the level the signal
   had. In simulation it follows a linear receiver within about 2 dB up to
   18 dB over the noise in the channel and stays there. The noise is the unit: absolute level is
   lost, and a strong signal beside the channel lowers everything in it.

   The share is measured over 64 us, so a key is followed at once, and over so
   few pairs it trembles: near a clean carrier, where a little share is a lot
   of gain, that put a skirt 10 dB high and 7 kHz wide round it and lifted the
   whole channel's noise by up to 6 dB. The gain therefore glides, over a
   quarter of a millisecond, and jumps only where a signal begins in plain
   noise or the measured gain is four times another. */
#ifndef SX1262_WIDE_H
#define SX1262_WIDE_H
#include <stdint.h>

#define SX_WIDE_PHOTOS 10000000u
#define SX_WIDE_RATE   125000u
#define SX_WIDE_BW     467000
#define SX_WIDE_OFFSET (-62500)          /* the tuning, below the channel */
/* (10 votes * 26/32 * 4/pi * 256 * 4)^2: a clean carrier's power in the channel. */
#define SX_WIDE_FULL   1.12e8f
#define SX_WIDE_NOISE  0.25f             /* the share noise alone puts there */
enum { SX_WIDE_TAPS = 64, SX_WIDE_BYTES = 5, SX_WIDE_DEC = 4, SX_WIDE_LOOK = 8 };
enum { SX_WIDE_GAINS = 164, SX_WIDE_GAIN_SHIFT = 23 };   /* gain[power of LOOK pairs >> 23] */

typedef struct {
    int16_t votes[256];                  /* a byte's I votes, and 256 times its Q votes */
    uint16_t gain[SX_WIDE_GAINS];        /* 1024 is an eighth */
    int16_t hist[2][2 * SX_WIDE_TAPS];   /* each written twice: one straight run */
    int16_t late[SX_WIDE_LOOK][2];
    uint32_t power[SX_WIDE_LOOK], sum;
    unsigned at, phase, look, glide;     /* glide: 32 times the gain in use */
    int last[2][2];                      /* the two votes before, I and Q */
} sx_wide_t;

/* 1.5 KB of state and tables, no allocation. */
void sx_wide_init(sx_wide_t *s);
void sx_wide_reset(sx_wide_t *s);        /* a gap in the stream */
/* 20 bytes in for each pair out. */
void sx_wide_block(sx_wide_t *s, const uint8_t *photos, int16_t *iq, unsigned pairs);
void sx_sign_votes(int16_t votes[256]);
#endif
