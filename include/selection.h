#ifndef SELECTION_H
#define SELECTION_H

#include "ga_types.h"
#include "rng.h"

/*
 * Reusable linear ranking probability table for efficient repeated parent
 * selection within a single generation (O(P log P) build, O(log P) draw).
 *
 * Ranks are ordered from worst (rank 0, highest conflicts) to best (rank P-1,
 * lowest conflicts). Linear ranking probabilities with selection pressure s
 * in [1.0, 2.0]:
 *   p(r) = (2 - s) / P + (2 * r * (s - 1)) / (P * (P - 1)),  r = 0..P-1
 * For P == 1, p(0) = 1.0.
 */
typedef struct {
    int *sorted_indices;
    double *cdf;
    int size;
} RankSelectionTable;

/*
 * Tournament selection with replacement.
 * Draws tournament_size random individuals from pop and returns the index
 * of the candidate with the lowest conflict count.
 * Returns -1 on invalid arguments or unevaluated individuals.
 */
int selection_tournament(const Population *pop, int tournament_size, Rng *rng);

/* Build a RankSelectionTable from an evaluated population. */
StatusCode rank_table_build(RankSelectionTable *table,
                            const Population *pop,
                            double selection_pressure);

/* Draw one parent index from a built RankSelectionTable. Returns -1 on error. */
int rank_table_select(const RankSelectionTable *table, Rng *rng);

/* Release memory owned by table and reset fields to zero/NULL. */
void rank_table_free(RankSelectionTable *table);

/*
 * Convenience single-call rank-based selection (builds, draws once, frees).
 * Returns -1 on invalid arguments, allocation failure, or unevaluated pop.
 */
int selection_rank_based(const Population *pop, double selection_pressure, Rng *rng);

/*
 * Dispatch parent selection according to cfg->selection_method.
 * Returns selected individual index or -1 on error.
 */
int selection_select_parent(const Population *pop, const GAConfig *cfg, Rng *rng);

#endif /* SELECTION_H */
