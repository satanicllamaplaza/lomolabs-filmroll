#ifndef FILM_ROLL_RNG_H
#define FILM_ROLL_RNG_H

#include <stddef.h>
#include <stdint.h>

/* Small seeded PRNG (xoshiro256**). All "random" batch choices go through
   one of these so a recipe + seed can reproduce a roll. */
typedef struct {
    uint64_t state[4];
} rng_t;

void rng_seed(rng_t *rng, uint64_t seed);
uint64_t rng_next(rng_t *rng);

/* Uniform double in [low, high). */
double rng_uniform(rng_t *rng, double low, double high);

/* Uniform integer in [0, bound). Returns 0 when bound == 0. */
uint32_t rng_below(rng_t *rng, uint32_t bound);

/* Stable per-filename hash used to derive independent streams per photo. */
uint64_t fnv1a_hash(const char *text);

uint64_t splitmix64(uint64_t *state);

#endif
