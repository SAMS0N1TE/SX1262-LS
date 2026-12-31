/* sx1262_wide.c, fed with photographs of a modelled chip: the sign of I on MISO
   while BUSY is high, of Q while it is low. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "check.h"
#include "sx1262_wide.h"

#define PI 3.14159265358979
enum { PAIRS = 4096, SKIP = 64 };
static uint8_t photo[PAIRS * SX_WIDE_BYTES * SX_WIDE_DEC];
static int16_t out[PAIRS * 2];

static double gauss(void) { const double u = uniform(), v = uniform(); return sqrt(-2 * log(u)) * cos(2 * PI * v); }
/* hz off the channel; amp against noise of 1 at the comparator. The chip's
   clock runs 13 ppm off the sampler's. */
static void feed(uint32_t seed, double hz, double amp, double noise)
{
    static sx_wide_t s;
    sx_wide_init(&s);
    rng_state = seed * 7919 + 1;
    long seen = -1;
    int i = 1, q = 1;
    memset(photo, 0, sizeof photo);
    for (long n = 0; n < (long)sizeof photo * 4; n++) {
        const double t = n / 10e6 * (1 + 13e-6);
        const long sign = (long)(t * 1e6);
        if (sign != seen) {
            const double p = 2 * PI * (hz - SX_WIDE_OFFSET) * sign / 1e6;
            i = amp * cos(p) + noise * gauss() > 0; q = amp * sin(p) + noise * gauss() > 0; seen = sign;
        }
        const double b = t * 16e6;
        const int busy = b - floor(b) < 0.5;
        photo[n / 4] |= (uint8_t)(((busy ? i : q) | busy << 1) << (n % 4 * 2));
    }
    /* In uneven pieces: the state carries over. */
    for (unsigned at = 0, step = 64; at < PAIRS; at += step, step = step == 64 ? 192 : 64) {
        if (step > PAIRS - at) step = PAIRS - at;
        sx_wide_block(&s, photo + at * SX_WIDE_BYTES * SX_WIDE_DEC, out + 2 * at, step);
    }
}
static double level(double hz)
{
    double re = 0, im = 0;
    for (int n = SKIP; n < PAIRS; n++) {
        const double p = -2 * PI * hz * n / SX_WIDE_RATE;
        re += out[2 * n] * cos(p) - out[2 * n + 1] * sin(p);
        im += out[2 * n] * sin(p) + out[2 * n + 1] * cos(p);
    }
    return hypot(re, im) / (PAIRS - SKIP);
}
static double rms(void)
{
    double e = 0;
    for (int n = SKIP; n < PAIRS; n++) e += (double)out[2 * n] * out[2 * n] + (double)out[2 * n + 1] * out[2 * n + 1];
    return sqrt(e / (PAIRS - SKIP));
}
static double beside_db(double hz, double off)
{
    double e = 0;
    int n = 0;
    for (double d = off; d < off + 4000; d += 250, n += 2) e += pow(level(hz + d), 2) + pow(level(hz - d), 2);
    return 10 * log10(e / n / pow(level(hz), 2));
}

int main(void)
{
    /* A carrier lands on its offset and side. */
    static const double AT[] = { -30000, -12500, 0, 7000, 30000 };
    for (unsigned k = 0; k < sizeof AT / sizeof AT[0]; k++) {
        feed(1, AT[k], 1, 0.1);
        const double in = level(AT[k]);
        CHECK(in > 5000 && in < 18000);
        if (AT[k] != 0) CHECK(level(-AT[k]) < in / 30);
        CHECK(rms() < in * 1.2);
    }
    /* One outside the channel is kept out. */
    feed(2, 0, 1, 0.1);
    const double in = rms();
    feed(2, 95000, 1, 0.1);
    CHECK(rms() < in / 30);
    /* The level grows with the signal and never clips. */
    static const double AMP[] = { 0, 1, 2, 4 };
    double last = 0;
    for (int k = 0; k < 4; k++) {
        feed(3, 5000, AMP[k], 1);
        const double now = rms();
        CHECK(now > last * 1.3);
        last = now;
        for (int n = 0; n < 2 * PAIRS; n++) CHECK(abs(out[n]) < 32767);
        if (!k) CHECK(now < 1000);
    }
    CHECK(last > 4000);
    /* The known fault: a strong neighbour takes the limiter over and the noise in the channel drops. */
    feed(4, 5000, 0, 1);
    const double quiet = rms();
    feed(4, 150000, 6, 1);
    printf("wide: noise %.1f dB down beside a strong carrier 150 kHz away\n", 20 * log10(quiet / rms()));
    CHECK(rms() < quiet / 1.4);
    /* A strong carrier has no skirt. */
    double skirt = 0, away = 0;
    for (uint32_t k = 0; k < 6; k++) {
        feed(20 + k, 5000, 3, 1);
        skirt += beside_db(5000, 1500) / 6; away += beside_db(5000, 30000) / 6;
    }
    printf("wide: skirt %.1f dB, %.1f dB further off\n", skirt, away);
    CHECK(skirt < away + 6);
    /* Noise, then a clean carrier: at its height within 25 pairs (200 us). */
    static sx_wide_t s;
    static int16_t key[PAIRS * 2];
    sx_wide_init(&s);
    feed(31, 5000, 0, 1);
    sx_wide_block(&s, photo, out, PAIRS);
    feed(32, 5000, 3, 1);
    sx_wide_block(&s, photo, key, PAIRS);
    double top = 0, early = 0;
    for (int n = 0; n < 2000; n++) top += hypot(key[2 * (n + 1000)], key[2 * (n + 1000) + 1]) / 2000;
    for (int n = 0; n < 40; n++) early += hypot(key[2 * (n + 25)], key[2 * (n + 25) + 1]) / 40;
    CHECK(early > top * 0.6);
    puts("wide: ok");
    return 0;
}
