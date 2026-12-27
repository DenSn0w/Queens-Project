#include "selection.h"

#include <stdlib.h>

typedef struct {
    int index;
    int conflicts;
} RankedEntry;

/* Sort descending by conflicts (worst = rank 0, best = rank P-1); tie-break by index */
static int compare_ranked_desc(const void *lhs, const void *rhs) {
    const RankedEntry *a = (const RankedEntry *)lhs;
    const RankedEntry *b = (const RankedEntry *)rhs;

    if (a->conflicts > b->conflicts) {
        return -1;
    }
    if (a->conflicts < b->conflicts) {
        return 1;
    }
    if (a->index < b->index) {
        return -1;
    }
    if (a->index > b->index) {
        return 1;
    }
    return 0;
}

static int population_all_evaluated(const Population *pop) {
    int i;

    if (pop == NULL || pop->individuals == NULL || pop->size < 1) {
        return 0;
    }
    for (i = 0; i < pop->size; ++i) {
        if (!pop->individuals[i].is_evaluated) {
            return 0;
        }
    }
    return 1;
}

int selection_tournament(const Population *pop, int tournament_size, Rng *rng) {
    int i;
    int best_idx;
    int candidate_idx;

    if (pop == NULL || pop->individuals == NULL || rng == NULL) {
        return -1;
    }
    if (pop->size < 1 || tournament_size < 1 || tournament_size > pop->size) {
        return -1;
    }
    if (!population_all_evaluated(pop)) {
        return -1;
    }

    best_idx = rng_next_int(rng, pop->size);
    for (i = 1; i < tournament_size; ++i) {
        candidate_idx = rng_next_int(rng, pop->size);
        if (pop->individuals[candidate_idx].conflicts <
            pop->individuals[best_idx].conflicts) {
            best_idx = candidate_idx;
        }
    }

    return best_idx;
}

StatusCode rank_table_build(RankSelectionTable *table,
                            const Population *pop,
                            double selection_pressure) {
    RankedEntry *entries;
    int n;
    int r;
    double cumulative = 0.0;

    if (table == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    table->sorted_indices = NULL;
    table->cdf = NULL;
    table->size = 0;

    if (pop == NULL || pop->individuals == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (pop->size < 1) {
        return STATUS_ERR_INVALID_ARG;
    }
    if (!(selection_pressure >= 1.0 && selection_pressure <= 2.0)) {
        return STATUS_ERR_INVALID_CONFIG;
    }
    if (!population_all_evaluated(pop)) {
        return STATUS_ERR_INVALID_ARG;
    }

    n = pop->size;
    entries = (RankedEntry *)malloc((size_t)n * sizeof(RankedEntry));
    table->sorted_indices = (int *)malloc((size_t)n * sizeof(int));
    table->cdf = (double *)malloc((size_t)n * sizeof(double));
    if (entries == NULL || table->sorted_indices == NULL || table->cdf == NULL) {
        free(entries);
        rank_table_free(table);
        return STATUS_ERR_ALLOC;
    }

    for (r = 0; r < n; ++r) {
        entries[r].index = r;
        entries[r].conflicts = pop->individuals[r].conflicts;
    }
    qsort(entries, (size_t)n, sizeof(RankedEntry), compare_ranked_desc);

    for (r = 0; r < n; ++r) {
        double prob;
        table->sorted_indices[r] = entries[r].index;
        if (n == 1) {
            prob = 1.0;
        } else {
            /*
             * Linear ranking probability (Baker, 1985):
             *   p(r) = (2 - s) / P + (2 * r * (s - 1)) / (P * (P - 1))
             * Rank 0 is worst, rank P-1 is best; sum_{r=0}^{P-1} p(r) = 1.
             */
            double dn = (double)n;
            prob = (2.0 - selection_pressure) / dn +
                   (2.0 * (double)r * (selection_pressure - 1.0)) /
                       (dn * (dn - 1.0));
        }
        cumulative += prob;
        table->cdf[r] = cumulative;
    }
    /* Clamp final CDF entry to 1.0 to absorb floating-point rounding */
    table->cdf[n - 1] = 1.0;
    table->size = n;

    free(entries);
    return STATUS_OK;
}

int rank_table_select(const RankSelectionTable *table, Rng *rng) {
    double u;
    int low;
    int high;
    int mid;

    if (table == NULL || table->sorted_indices == NULL || table->cdf == NULL ||
        table->size < 1 || rng == NULL) {
        return -1;
    }

    u = rng_next_double(rng);
    low = 0;
    high = table->size - 1;
    while (low < high) {
        mid = low + (high - low) / 2;
        if (u < table->cdf[mid]) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }

    return table->sorted_indices[low];
}

void rank_table_free(RankSelectionTable *table) {
    if (table == NULL) {
        return;
    }
    free(table->sorted_indices);
    free(table->cdf);
    table->sorted_indices = NULL;
    table->cdf = NULL;
    table->size = 0;
}

int selection_rank_based(const Population *pop, double selection_pressure, Rng *rng) {
    RankSelectionTable table;
    int selected;

    if (rank_table_build(&table, pop, selection_pressure) != STATUS_OK) {
        return -1;
    }
    selected = rank_table_select(&table, rng);
    rank_table_free(&table);
    return selected;
}

int selection_select_parent(const Population *pop, const GAConfig *cfg, Rng *rng) {
    if (pop == NULL || cfg == NULL || rng == NULL) {
        return -1;
    }

    switch (cfg->selection_method) {
        case SELECTION_TOURNAMENT:
            return selection_tournament(pop, cfg->tournament_size, rng);
        case SELECTION_RANK:
            return selection_rank_based(pop, cfg->rank_selection_pressure, rng);
        default:
            return -1;
    }
}
