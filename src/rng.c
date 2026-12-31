#include "rng.h"

static uint64_t rotl(uint64_t value, int shift)
{
    return (value << shift) | (value >> (64 - shift));
}

uint64_t splitmix64(uint64_t *state)
{
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void rng_seed(rng_t *rng, uint64_t seed)
{
    uint64_t state = seed;
    for (int i = 0; i < 4; i++) {
        rng->state[i] = splitmix64(&state);
    }
}

uint64_t rng_next(rng_t *rng)
{
    uint64_t *s = rng->state;
    const uint64_t result = rotl(s[1] * 5, 7) * 9;
    const uint64_t t = s[1] << 17;

    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 45);

    return result;
}

double rng_uniform(rng_t *rng, double low, double high)
{
    /* 53 bits of randomness -> double in [0, 1). */
    const double unit = (double)(rng_next(rng) >> 11) * (1.0 / 9007199254740992.0);
    return low + (high - low) * unit;
}

uint32_t rng_below(rng_t *rng, uint32_t bound)
{
    if (bound == 0) {
        return 0;
    }
    return (uint32_t)(rng_next(rng) % (uint64_t)bound);
}

uint64_t fnv1a_hash(const char *text)
{
    uint64_t hash = 1469598103934665603ULL;
    while (*text != '\0') {
        hash ^= (unsigned char)*text++;
        hash *= 1099511628211ULL;
    }
    return hash;
}
