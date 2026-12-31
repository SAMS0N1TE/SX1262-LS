#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)
/* Plain, repeatable noise: rand() differs between C libraries. */
static uint32_t rng_state __attribute__((unused)) = 1;
static inline double uniform(void)
{
    rng_state ^= rng_state << 13; rng_state ^= rng_state >> 17; rng_state ^= rng_state << 5;
    return (rng_state + 0.5) / 4294967296.0;
}
#endif
