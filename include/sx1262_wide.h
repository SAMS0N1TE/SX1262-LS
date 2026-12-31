/* One-bit I/Q behind the 467 kHz filter to 125000 complex samples/s.

   The sign bits update at 1 MS/s. Input is MISO (bit 0) and BUSY (bit 1) sampled
   at 10 MS/s, four samples to a byte, first sample in the low bits. A majority
   vote over five bytes gives one I/Q pair at 500 kS/s. A mixer removes the
   tuning offset (1/16 of the sign-bit rate, which keeps the limiter's harmonics
   out of the middle 76 kHz of the channel) and a FIR decimates by four. Three
   taps ahead of the mixer correct the vote's 0.5 dB droop at the far band edge,
   which amplitude recovery would otherwise expand to 8 dB.

   Amplitude recovery: hard limiting keeps the total power constant, so the
   in-channel share of it depends on SNR, about a quarter for noise alone and
   nearly all of it for a clean signal. That share gives the SNR and the SNR sets
   the output level. In simulation it tracks a linear receiver within about 2 dB
   up to 18 dB SNR in the channel, then saturates. Levels are relative to the
   noise floor, and a strong adjacent signal suppresses the whole channel.

   The share is averaged over 64 us to follow keying, which leaves estimation
   noise. Applied directly, that noise modulates strong carriers with sidebands
   10 dB high and 7 kHz wide and raises the channel's noise floor by up to 6 dB.
   Gain is therefore interpolated over 250 us and only steps at the onset of a
   signal or when the new gain differs by a factor of four. */
#ifndef SX1262_WIDE_H
#define SX1262_WIDE_H
#include <stdint.h>

#define SX_WIDE_PIN_HZ 10000000u
#define SX_WIDE_RATE   125000u
#define SX_WIDE_BW     467000
#define SX_WIDE_OFFSET (-62500)          /* tuning relative to the channel */
/* (10 votes * 26/32 * 4/pi * 256 * 4)^2: in-channel power of a clean carrier. */
#define SX_WIDE_FULL   1.12e8f
#define SX_WIDE_NOISE  0.25f             /* in-channel share for noise alone */
enum { SX_WIDE_TAPS = 64, SX_WIDE_BYTES = 5, SX_WIDE_DEC = 4, SX_WIDE_LOOK = 8 };
enum { SX_WIDE_GAINS = 164, SX_WIDE_GAIN_SHIFT = 23 };   /* gain[power of LOOK pairs >> 23] */

typedef struct {
    int16_t votes[256];                  /* I votes of a byte plus 256 times its Q votes */
    uint16_t gain[SX_WIDE_GAINS];        /* 1024 = 1/8 */
    int16_t hist[2][2 * SX_WIDE_TAPS];   /* written twice for contiguous reads */
    int16_t late[SX_WIDE_LOOK][2];
    uint32_t power[SX_WIDE_LOOK], sum;
    unsigned at, phase, look, glide;     /* glide: current gain times 32 */
    int last[2][2];                      /* previous two votes, I and Q */
} sx_wide_t;

/* 1.5 KB of state and tables, no allocation. */
void sx_wide_init(sx_wide_t *s);
void sx_wide_reset(sx_wide_t *s);        /* call after a gap in the stream */
/* Consumes 20 bytes per output sample. */
void sx_wide_block(sx_wide_t *s, const uint8_t *pins, int16_t *iq, unsigned pairs);
void sx_sign_votes(int16_t votes[256]);
#endif
