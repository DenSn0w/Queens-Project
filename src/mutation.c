#include "student_b_api.h"
#include "validator.h"

static StatusCode check_individual(const Individual *ind, Rng *rng) {
    if (!ind || !ind->genes || !rng) return STATUS_ERR_NULL_PTR;
    ValidationStatus status = validate_permutation(ind->genes, ind->board_size);
    if (status == VALID_ERR_ALLOC) return STATUS_ERR_ALLOC;
    return status == VALID_OK ? STATUS_OK : STATUS_ERR_INVALID_ARG;
}

static void positions(int n, Rng *rng, int *a, int *b) {
    *a = rng_next_int(rng, n);
    *b = rng_next_int(rng, n - 1);
    if (*b >= *a) ++*b;
}

static void swap_genes(Individual *ind, int a, int b) {
    int tmp = ind->genes[a];
    ind->genes[a] = ind->genes[b];
    ind->genes[b] = tmp;
}

static void invalidate(Individual *ind) {
    ind->is_evaluated = false;
    ind->conflicts = -1;
}

StatusCode mutation_swap(Individual *ind, Rng *rng) {
    StatusCode st = check_individual(ind, rng);
    if (st != STATUS_OK || ind->board_size == 1) return st;
    int a, b;
    positions(ind->board_size, rng, &a, &b);
    swap_genes(ind, a, b);
    invalidate(ind);
    return STATUS_OK;
}

StatusCode mutation_inversion(Individual *ind, Rng *rng) {
    StatusCode st = check_individual(ind, rng);
    if (st != STATUS_OK || ind->board_size == 1) return st;
    int a, b;
    positions(ind->board_size, rng, &a, &b);
    if (a > b) {
        int tmp = a;
        a = b;
        b = tmp;
    }
    while (a < b) swap_genes(ind, a++, b--);
    invalidate(ind);
    return STATUS_OK;
}

StatusCode mutation_apply(Individual *ind, const GAConfig *cfg, Rng *rng) {
    if (!cfg) return STATUS_ERR_NULL_PTR;
    if (!(cfg->mutation_prob >= 0 && cfg->mutation_prob <= 1) ||
        (cfg->mutation_method != MUTATION_SWAP && cfg->mutation_method != MUTATION_INVERSION))
        return STATUS_ERR_INVALID_CONFIG;
    StatusCode st = check_individual(ind, rng);
    if (st != STATUS_OK) return st;
    if (rng_next_double(rng) >= cfg->mutation_prob) return STATUS_OK;
    return cfg->mutation_method == MUTATION_SWAP ?
        mutation_swap(ind, rng) : mutation_inversion(ind, rng);
}
