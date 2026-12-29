#include "student_b_api.h"
#include "representation.h"
#include "validator.h"

static StatusCode check_buffers(const Individual *p1, const Individual *p2,
                                const Individual *c1, const Individual *c2, Rng *rng) {
    if (!p1 || !p2 || !c1 || !c2 || !rng ||
        !p1->genes || !p2->genes || !c1->genes || !c2->genes)
        return STATUS_ERR_NULL_PTR;
    int n = p1->board_size;
    if (n < 1 || n > NQUEENS_MAX_BOARD_SIZE || p2->board_size != n ||
        c1->board_size != n || c2->board_size != n)
        return STATUS_ERR_INVALID_ARG;
    if (c1->genes == c2->genes || c1->genes == p1->genes ||
        c1->genes == p2->genes || c2->genes == p1->genes || c2->genes == p2->genes)
        return STATUS_ERR_INVALID_ARG;
    ValidationStatus v1 = validate_permutation(p1->genes, n);
    ValidationStatus v2 = validate_permutation(p2->genes, n);
    if (v1 == VALID_ERR_ALLOC || v2 == VALID_ERR_ALLOC) return STATUS_ERR_ALLOC;
    return v1 == VALID_OK && v2 == VALID_OK ? STATUS_OK : STATUS_ERR_INVALID_ARG;
}

/* Draw two distinct positions uniformly, then sort them. */
static void choose_segment(int n, Rng *rng, int *left, int *right) {
    *left = rng_next_int(rng, n);
    *right = n == 1 ? *left : rng_next_int(rng, n - 1);
    if (n > 1 && *right >= *left) ++*right;
    if (*left > *right) {
        int tmp = *left;
        *left = *right;
        *right = tmp;
    }
}

static void invalidate(Individual *child) {
    child->is_evaluated = false;
    child->conflicts = -1;
}

static void ox_child(const Individual *first, const Individual *second,
                     Individual *child, int left, int right) {
    bool used[NQUEENS_MAX_BOARD_SIZE] = {false};
    int n = first->board_size;
    for (int i = left; i <= right; ++i) {
        int gene = first->genes[i];
        child->genes[i] = gene;
        used[gene] = true;
    }
    int dest = (right + 1) % n;
    for (int k = 0; k < n; ++k) {
        int gene = second->genes[(right + 1 + k) % n];
        if (!used[gene]) {
            child->genes[dest] = gene;
            used[gene] = true;
            dest = (dest + 1) % n;
        }
    }
    invalidate(child);
}

static void pmx_child(const Individual *first, const Individual *second,
                      Individual *child, int left, int right) {
    int mapping[NQUEENS_MAX_BOARD_SIZE];
    int n = first->board_size;
    for (int i = 0; i < n; ++i) mapping[i] = -1;
    for (int i = left; i <= right; ++i) {
        child->genes[i] = first->genes[i];
        mapping[first->genes[i]] = second->genes[i];
    }
    /* Outside the segment, follow the mapping until the value is not used inside. */
    for (int i = 0; i < n; ++i) {
        if (i >= left && i <= right) continue;
        int gene = second->genes[i];
        while (mapping[gene] != -1) gene = mapping[gene];
        child->genes[i] = gene;
    }
    invalidate(child);
}

StatusCode crossover_ox(const Individual *p1, const Individual *p2,
                        Individual *c1, Individual *c2, Rng *rng) {
    StatusCode st = check_buffers(p1, p2, c1, c2, rng);
    if (st != STATUS_OK) return st;
    int left, right;
    choose_segment(p1->board_size, rng, &left, &right);
    ox_child(p1, p2, c1, left, right);
    ox_child(p2, p1, c2, left, right);
    return STATUS_OK;
}

StatusCode crossover_pmx(const Individual *p1, const Individual *p2,
                         Individual *c1, Individual *c2, Rng *rng) {
    StatusCode st = check_buffers(p1, p2, c1, c2, rng);
    if (st != STATUS_OK) return st;
    int left, right;
    choose_segment(p1->board_size, rng, &left, &right);
    pmx_child(p1, p2, c1, left, right);
    pmx_child(p2, p1, c2, left, right);
    return STATUS_OK;
}

StatusCode crossover_apply(const Individual *p1, const Individual *p2,
                           Individual *c1, Individual *c2,
                           const GAConfig *cfg, Rng *rng) {
    if (!cfg || !rng) return STATUS_ERR_NULL_PTR;
    if (!(cfg->crossover_prob >= 0 && cfg->crossover_prob <= 1) ||
        (cfg->crossover_method != CROSSOVER_OX && cfg->crossover_method != CROSSOVER_PMX))
        return STATUS_ERR_INVALID_CONFIG;
    if (rng_next_double(rng) < cfg->crossover_prob) {
        return cfg->crossover_method == CROSSOVER_OX ?
            crossover_ox(p1, p2, c1, c2, rng) : crossover_pmx(p1, p2, c1, c2, rng);
    }
    StatusCode st = check_buffers(p1, p2, c1, c2, rng);
    if (st != STATUS_OK) return st;
    st = individual_copy(c1, p1);
    if (st != STATUS_OK) return st;
    return individual_copy(c2, p2);
}
