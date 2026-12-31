/* fsk_bits.c: bits out of a 31250 S/s stream, clean, off tune, upside down and
   from the signs of a noisy carrier; then a real SX1262 recording. */
#include <math.h>
#include <string.h>
#include "check.h"
#include "fsk_bits.h"

#define PI 3.14159265358979
enum { RATE = 31250, OVER = 8, BYTES = 300 };
#define SYNC 0x4469481fu
static uint8_t s_sent[BYTES], s_got[1024], s_frame[8];
static int s_n, s_starts, s_good;
static bool s_inv;
static void out(void *ctx, uint8_t b, bool restarted, bool inverted)
{
    (void)ctx;
    if (restarted) { s_n = 0; ++s_starts; }
    s_inv = inverted;
    if (s_n < (int)sizeof(s_got)) s_got[s_n++] = b;
    if (s_n == 8 && !memcmp(s_got, s_frame, 8)) ++s_good;
}
static uint32_t s_seed;
static double noise(void)
{
    double v = 0;
    for (int k = 0; k < 6; ++k) { s_seed = s_seed * 1664525u + 1013904223u; v += (s_seed >> 8) / 8388608.0 - 1; }
    return v * 0.7071;                                     /* about one unit of power */
}
/* Returns wrong bits in the frame, or -1 when no frame began. */
static int run(double offset, double clock, bool invert, bool signs, double snr_db)
{
    fsk_bits_t s; s_n = s_starts = 0; s_seed = 7;
    CHECK(fsk_bits_init(&s, RATE, 4800, 2400, SYNC, out, NULL));
    static uint8_t bits[4096]; int nb = 0;
    for (int k = 0; k < 320; ++k) bits[nb++] = k & 1;
    for (int k = 31; k >= 0; --k) bits[nb++] = SYNC >> k & 1;
    for (int k = 0; k < BYTES; ++k) {
        s_seed = s_seed * 1664525u + 1013904223u; s_sent[k] = (uint8_t)(s_seed >> 16);
        for (int j = 7; j >= 0; --j) bits[nb++] = s_sent[k] >> j & 1;
    }
    const double rate = (double)RATE * OVER, amp = pow(10, snr_db / 20) / sqrt(OVER);
    double ph = 0, shaped = 0; int16_t iq[2];
    const int samples = (int)((nb + 8) * (double)RATE / 4800 / clock);
    for (int k = 0; k < samples; ++k) {
        double a = 0, b = 0;
        for (int o = 0; o < OVER; ++o) {
            int at = (int)((k * (double)OVER + o) * 4800 * clock / rate); if (at >= nb) at = nb - 1;
            shaped += 0.12 * ((bits[at] ? 1 : -1) - shaped);
            ph += 2 * PI * (offset + (invert ? -2400 : 2400) * shaped) / rate;
            double re = amp * cos(ph) + noise() * 0.70710678, im = amp * sin(ph) + noise() * 0.70710678;
            if (signs) { re = re >= 0 ? 1 : -1; im = im >= 0 ? 1 : -1; }
            a += re; b += im;
        }
        iq[0] = (int16_t)lround(a / OVER * 4000); iq[1] = (int16_t)lround(b / OVER * 4000);
        fsk_bits_feed(&s, iq, 1);
    }
    if (!s_starts || s_n < BYTES) return -1;
    int bad = 0;
    for (int k = 0; k < BYTES; ++k) bad += __builtin_popcount((uint8_t)(s_got[k] ^ (s_inv ? 0xff : 0)) ^ s_sent[k]);
    return bad;
}
/* tests/data/fsk_433.iq16: 125 kS/s from sx1262_wide.c, our own 4800 baud test
   packet, four copies. Averaged down to a rate the bit clock takes. */
static void recording(const char *path)
{
    static int16_t iq[2 * 32768];
    static const uint8_t sent[8] = { 0x54, 0x45, 0x53, 0x54, 0x10, 0x20, 0x30, 0x47 };
    FILE *f = fopen(path, "rb");
    CHECK(f);
    const int n = (int)fread(iq, 4, 32768, f);
    fclose(f);
    CHECK(n == 32767);
    memcpy(s_frame, sent, sizeof sent);
    fsk_bits_t s;
    s_n = s_starts = s_good = 0;
    CHECK(fsk_bits_init(&s, 62500, 4800, 5000, 0x2DD44C53, out, NULL));
    for (int k = 0; k + 1 < n; k += 2) {
        const int16_t pair[2] = { (int16_t)((iq[2 * k] + iq[2 * k + 2]) / 2), (int16_t)((iq[2 * k + 1] + iq[2 * k + 3]) / 2) };
        fsk_bits_feed(&s, pair, 1);
    }
    printf("recording: %d of 4 packets read byte for byte\n", s_good);
    CHECK(s_good == 4);
}
int main(int argc, char **argv)
{
    fsk_bits_t s;
    CHECK(fsk_bits_init(&s, RATE, 9600, 5000, SYNC, out, NULL));
    CHECK(!fsk_bits_init(&s, RATE, 19200, 5000, SYNC, out, NULL));
    CHECK(!fsk_bits_init(&s, RATE, 1200, 5000, SYNC, out, NULL));
    CHECK(!fsk_bits_init(&s, RATE, 0, 5000, SYNC, out, NULL));

    CHECK(run(0, 1, false, false, 25) == 0 && !s_inv);
    CHECK(run(0, 1, true, false, 25) == 0 && s_inv);
    CHECK(run(2500, 1.0002, false, false, 25) == 0);
    CHECK(run(-2500, 0.9998, false, false, 25) == 0);

    CHECK(run(0, 1, false, true, 20) == 0);
    CHECK(run(1500, 1.0001, true, true, 20) == 0);
    const int weak = run(800, 1, false, true, 11);
    printf("signs at 11 dB: %d wrong of %d\n", weak, BYTES * 8);
    CHECK(weak >= 0 && weak < BYTES * 8 / 100);

    /* A minute of noise. */
    s_n = s_starts = 0; s_seed = 3;
    CHECK(fsk_bits_init(&s, RATE, 4800, 2400, SYNC, out, NULL));
    for (int k = 0; k < RATE * 60; ++k) { const int16_t iq[2] = { (int16_t)(noise() * 3000), (int16_t)(noise() * 3000) }; fsk_bits_feed(&s, iq, 1); }
    CHECK(s_starts <= 1);

    if (argc > 1) recording(argv[1]);
    puts("fsk_bits: ok");
    return 0;
}
