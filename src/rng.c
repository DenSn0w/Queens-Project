#include "rng.h"
#include <stddef.h>

/*
 * SplitMix64 finalizer used to expand any 64-bit seed (including 0)
 * into a well-distributed non-zero initial state for xorshift64*.
 */
static uint64_t splitmix64_step(uint64_t *x) {
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void rng_seed(Rng *rng, uint64_t seed) {
    uint64_t sm_state;
    uint64_t mixed;

    if (rng == NULL) {
        return;
    }

    sm_state = seed;
    mixed = splitmix64_step(&sm_state);
    if (mixed == 0ULL) {
        mixed = splitmix64_step(&sm_state);
    }
    if (mixed == 0ULL) {
        mixed = 0xD1B54A32D192ED03ULL;
    }
    rng->state = mixed;
}

uint64_t rng_next_u64(Rng *rng) {
    uint64_t x;

    if (rng == NULL) {
        return 0ULL;
    }

    if (rng->state == 0ULL) {
        rng_seed(rng, 0ULL);
    }

    x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

int rng_next_int(Rng *rng, int bound) {
    uint64_t ubound;
    uint64_t threshold;
    uint64_t r;

    if (rng == NULL || bound <= 0) {
        return 0;
    }
    if (bound == 1) {
        return 0;
    }

    ubound = (uint64_t)bound;
    /* Rejection sampling avoids modulo bias across [0, ubound - 1] */
    threshold = (uint64_t)(0ULL - ubound) % ubound;
    do {
        r = rng_next_u64(rng);
    } while (r < threshold);

    return (int)(r % ubound);
}

int rng_range(Rng *rng, int min_val, int max_val) {
    uint64_t span;

    if (rng == NULL || max_val <= min_val) {
        return min_val;
    }

    /* Compute span using unsigned arithmetic to prevent signed overflow */
    span = (uint64_t)((int64_t)max_val - (int64_t)min_val) + 1ULL;
    if (span == 0ULL) {
        return min_val;
    }

    {
        uint64_t threshold = (uint64_t)(0ULL - span) % span;
        uint64_t r;
        do {
            r = rng_next_u64(rng);
        } while (r < threshold);
        return (int)((int64_t)min_val + (int64_t)(r % span));
    }
}

double rng_next_double(Rng *rng) {
    uint64_t bits;

    if (rng == NULL) {
        return 0.0;
    }

    /* Take top 53 bits for an exact uniform IEEE-754 double in [0.0, 1.0) */
    bits = rng_next_u64(rng) >> 11;
    return (double)bits * (1.0 / 9007199254740992.0);
}
