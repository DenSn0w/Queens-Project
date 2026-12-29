#include "part_b_internal.h"
#include "representation.h"
#include "fitness.h"
#include "selection.h"
#include "validator.h"
#include <stdlib.h>

typedef struct {
    int index;
    int conflicts;
} EliteEntry;

static int compare_elites(const void *a, const void *b) {
    const EliteEntry *x = a, *y = b;
    if (x->conflicts != y->conflicts) return x->conflicts < y->conflicts ? -1 : 1;
    return (x->index > y->index) - (x->index < y->index);
}

StatusCode evaluate_until_stop(Population *pop, long long *counter, long long budget) {
    if (!pop || !pop->individuals || !counter) return STATUS_ERR_NULL_PTR;
    for (int i = 0; i < pop->size; ++i) {
        Individual *ind = &pop->individuals[i];
        if (!ind->is_evaluated) {
            if (*counter >= budget) break;
            StatusCode st = fitness_evaluate_individual(ind, counter);
            if (st != STATUS_OK) return st;
        }
        if (ind->conflicts == 0) {
            ValidationStatus vs = validate_individual_solution(ind);
            if (vs == VALID_OK) break;
            return vs == VALID_ERR_ALLOC ? STATUS_ERR_ALLOC : STATUS_ERR_INVALID_ARG;
        }
    }
    return STATUS_OK;
}

static int choose_parent(const Population *pop, const GAConfig *cfg,
                         const RankSelectionTable *rank, Rng *rng) {
    return cfg->selection_method == SELECTION_RANK ?
        rank_table_select(rank, rng) : selection_tournament(pop, cfg->tournament_size, rng);
}

StatusCode replacement_next_generation(const Population *current, Population *next,
                                       const GAConfig *cfg, Rng *rng, long long *counter) {
    if (!current || !next || !cfg || !rng || !counter || !current->individuals)
        return STATUS_ERR_NULL_PTR;
    if (current == next || (next->individuals && current->individuals == next->individuals) ||
        current->size != cfg->population_size || current->board_size != cfg->board_size ||
        *counter < 0 || *counter > cfg->max_evaluations)
        return STATUS_ERR_INVALID_ARG;
    StatusCode st = config_validate(cfg, NULL, 0);
    if (st != STATUS_OK) return st;
    for (int i = 0; i < current->size; ++i) {
        const Individual *ind = &current->individuals[i];
        if (!ind->is_evaluated || ind->conflicts < 0 || !ind->genes ||
            ind->board_size != current->board_size)
            return STATUS_ERR_INVALID_ARG;
    }

    Population temp = {0};
    RankSelectionTable rank = {0};
    Individual spare = {0};
    EliteEntry *order = NULL;
    st = population_init(&temp, cfg->population_size, cfg->board_size);
    if (st != STATUS_OK) goto cleanup;

    if (cfg->elite_count > 0) {
        if ((size_t)current->size > SIZE_MAX / sizeof(*order)) {
            st = STATUS_ERR_ALLOC;
            goto cleanup;
        }
        order = malloc((size_t)current->size * sizeof(*order));
        if (!order) { st = STATUS_ERR_ALLOC; goto cleanup; }
        for (int i = 0; i < current->size; ++i)
            order[i] = (EliteEntry){i, current->individuals[i].conflicts};
        qsort(order, (size_t)current->size, sizeof(*order), compare_elites);
        for (int i = 0; i < cfg->elite_count; ++i) {
            st = individual_copy(&temp.individuals[i], &current->individuals[order[i].index]);
            if (st != STATUS_OK) goto cleanup;
        }
    }
    if (cfg->selection_method == SELECTION_RANK) {
        st = rank_table_build(&rank, current, cfg->rank_selection_pressure);
        if (st != STATUS_OK) goto cleanup;
    }
    if ((temp.size - cfg->elite_count) % 2 != 0) {
        st = individual_init(&spare, cfg->board_size);
        if (st != STATUS_OK) goto cleanup;
    }

    for (int i = cfg->elite_count; i < temp.size;) {
        int p1 = choose_parent(current, cfg, &rank, rng);
        int p2 = choose_parent(current, cfg, &rank, rng);
        if (p1 < 0 || p2 < 0) { st = STATUS_ERR_INVALID_ARG; goto cleanup; }
        Individual *c1 = &temp.individuals[i++];
        Individual *c2 = i < temp.size ? &temp.individuals[i++] : &spare;
        st = crossover_apply(&current->individuals[p1], &current->individuals[p2],
                             c1, c2, cfg, rng);
        if (st != STATUS_OK) goto cleanup;
        st = mutation_apply(c1, cfg, rng);
        if (st != STATUS_OK) goto cleanup;
        c1->is_evaluated = false;
        c1->conflicts = -1;
        if (c2 != &spare) {
            st = mutation_apply(c2, cfg, rng);
            if (st != STATUS_OK) goto cleanup;
            c2->is_evaluated = false;
            c2->conflicts = -1;
        }
    }
    st = evaluate_until_stop(&temp, counter, cfg->max_evaluations);
    if (st == STATUS_OK) {
        population_free(next);
        *next = temp;
        temp = (Population){0};
    }

cleanup:
    free(order);
    rank_table_free(&rank);
    individual_free(&spare);
    population_free(&temp);
    return st;
}
