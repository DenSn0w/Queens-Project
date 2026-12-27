#ifndef INITIALIZATION_H
#define INITIALIZATION_H

#include "ga_types.h"
#include "rng.h"

/*
 * Generate a uniformly random permutation [0..board_size-1] in ind->genes
 * using the Fisher-Yates shuffle algorithm.
 * Resets ind->conflicts = -1 and ind->is_evaluated = false.
 */
StatusCode init_individual_permutation(Individual *ind, Rng *rng);

/*
 * Initialize every individual in pop with an independent random permutation
 * via Fisher-Yates shuffle.
 */
StatusCode init_population(Population *pop, Rng *rng);

#endif /* INITIALIZATION_H */
