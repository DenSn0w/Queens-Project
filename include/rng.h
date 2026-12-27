#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/*
 * Deterministic, portable 64-bit PRNG (SplitMix64 seeding + xorshift64* state).
 * Ensures identical sequences across platforms for the same seed.
 */
typedef struct {
    uint64_t state;
} Rng;

/* Initialize PRNG state from an arbitrary 64-bit seed (seed == 0 is valid). */
void rng_seed(Rng *rng, uint64_t seed);

/* Return next uniformly distributed 64-bit unsigned integer. */
uint64_t rng_next_u64(Rng *rng);

/*
 * Return unbiased integer in [0, bound - 1] using rejection sampling.
 * Returns 0 if rng is NULL or bound <= 0.
 */
int rng_next_int(Rng *rng, int bound);

/*
 * Return unbiased integer in [min_val, max_val] inclusive.
 * Returns min_val if rng is NULL or max_val <= min_val.
 */
int rng_range(Rng *rng, int min_val, int max_val);

/*
 * Return uniformly distributed double in [0.0, 1.0).
 * Returns 0.0 if rng is NULL.
 */
double rng_next_double(Rng *rng);

#endif /* RNG_H */
