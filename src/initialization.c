#include "initialization.h"

StatusCode init_individual_permutation(Individual *ind, Rng *rng) {
    int i;
    int j;
    int tmp;

    if (ind == NULL || ind->genes == NULL || rng == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (ind->board_size < NQUEENS_MIN_BOARD_SIZE ||
        ind->board_size > NQUEENS_MAX_BOARD_SIZE) {
        return STATUS_ERR_INVALID_BOARD_SIZE;
    }

    /* Start from the identity permutation [0, 1, ..., N-1] */
    for (i = 0; i < ind->board_size; ++i) {
        ind->genes[i] = i;
    }

    /* Fisher-Yates shuffle produces a uniformly random permutation */
    for (i = ind->board_size - 1; i > 0; --i) {
        j = rng_next_int(rng, i + 1);
        tmp = ind->genes[i];
        ind->genes[i] = ind->genes[j];
        ind->genes[j] = tmp;
    }

    ind->conflicts = -1;
    ind->is_evaluated = false;
    return STATUS_OK;
}

StatusCode init_population(Population *pop, Rng *rng) {
    int i;
    StatusCode st;

    if (pop == NULL || pop->individuals == NULL || rng == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (pop->size < 1) {
        return STATUS_ERR_INVALID_ARG;
    }

    for (i = 0; i < pop->size; ++i) {
        st = init_individual_permutation(&pop->individuals[i], rng);
        if (st != STATUS_OK) {
            return st;
        }
    }

    return STATUS_OK;
}
