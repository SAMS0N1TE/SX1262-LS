/* 2-FSK demodulator for a narrow I/Q stream: channel filter, discriminator,
   frequency offset tracking, clock recovery and a 32-bit sync search that
   accepts either polarity. No allocation; the caller owns the state. */
#ifndef FSK_BITS_H
#define FSK_BITS_H
#include <stdbool.h>
#include <stdint.h>
#define FSK_BITS_TAPS 25
#define FSK_BITS_BOX  16
/* Called with each byte after the sync word, MSB first. `restarted` marks the
   first byte of a frame. `inverted` means the sync word matched with inverted
   polarity; the bytes are passed on as received. */
typedef void (*fsk_bits_fn)(void *ctx, uint8_t byte, bool restarted, bool inverted);
typedef struct {
    float fir[FSK_BITS_TAPS], i[2 * FSK_BITS_TAPS], q[2 * FSK_BITS_TAPS];
    float box[FSK_BITS_BOX], sum, prev_i, prev_q, mean, last, phase, step, slow;
    unsigned at, box_n, box_at, warm;
    uint32_t sync, shift;
    uint8_t byte, bits;
    bool taken, framed, inverted, first;
    fsk_bits_fn out;
    void *ctx;
} fsk_bits_t;
/* False unless the rate gives 2.5 to 20 samples per bit. */
bool fsk_bits_init(fsk_bits_t *s, uint32_t rate_hz, uint32_t bitrate, uint32_t deviation_hz,
                   uint32_t sync, fsk_bits_fn out, void *ctx);
void fsk_bits_reset(fsk_bits_t *s);           /* call after a gap in the stream */
void fsk_bits_feed(fsk_bits_t *s, const int16_t *pairs, int n);
/* Carrier offset from the channel center, Hz. */
float fsk_bits_offset(const fsk_bits_t *s, uint32_t rate_hz);
#endif
