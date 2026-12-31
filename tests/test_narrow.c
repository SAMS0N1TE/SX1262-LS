/* sx1262_narrow.c with the same model of the pins as test_wide.c. */
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "check.h"
#include "sx1262_narrow.h"

#define PI 3.14159265358979
enum { PAIRS = 2048, SKIP = 32 };
static uint8_t photo[PAIRS * SX_NARROW_BYTES];
static int16_t out[PAIRS * 2];

static double level(double hz)
{
    double re = 0, im = 0;
    for (int n = SKIP; n < PAIRS; n++) {
        const double p = -2 * PI * hz * n / SX_NARROW_RATE;
        re += out[2 * n] * cos(p) - out[2 * n + 1] * sin(p);
        im += out[2 * n] * sin(p) + out[2 * n + 1] * cos(p);
    }
    return hypot(re, im) / (PAIRS - SKIP);
}
int main(void)
{
    static const double AT[] = { -6000, -2400, 0, 1000, 6000 };
    for (unsigned k = 0; k < sizeof AT / sizeof AT[0]; k++) {
        memset(photo, 0, sizeof photo);
        for (long n = 0; n < (long)sizeof photo * 4; n++) {
            const double t = n / 5e6, p = 2 * PI * (AT[k] - SX_NARROW_OFFSET) * floor(t * 250e3) / 250e3, b = t * 16e6;
            const int busy = b - floor(b) < 0.5;
            photo[n / 4] |= (uint8_t)(((busy ? cos(p) > 0 : sin(p) > 0) | busy << 1) << (n % 4 * 2));
        }
        static sx_narrow_t s;
        sx_narrow_init(&s);
        for (unsigned at = 0, step = 32; at < PAIRS; at += step, step = step == 32 ? 96 : 32) {
            if (step > PAIRS - at) step = PAIRS - at;
            sx_narrow_block(&s, photo + at * SX_NARROW_BYTES, out + 2 * at, step);
        }
        const double in = level(AT[k]);
        CHECK(in > 3000);
        if (AT[k] != 0) CHECK(level(-AT[k]) < in / 20);
    }
    puts("narrow: ok");
    return 0;
}
