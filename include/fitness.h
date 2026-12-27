#ifndef FITNESS_H
#define FITNESS_H

#include "ga_types.h"

/*
 * Count diagonal conflicts for a chromosome using:
 *   |genes[i] - genes[j]| == |i - j|, for all i < j.
 * Each conflicting pair is counted exactly once.
 * Returns -1 if genes is NULL or board_size < 1.
 */
int fitness_count_conflicts(const int *genes, int board_size);

/*
 * Evaluate a single individual, updating ind->conflicts and ind->is_evaluated.
 * Increments *eval_counter by 1 if eval_counter is non-NULL.
 */
StatusCode fitness_evaluate_individual(Individual *ind, long long *eval_counter);

/*
 * Evaluate all unevaluated individuals in pop while respecting max_evaluations
 * (when max_evaluations > 0 and eval_counter != NULL).
 * If evaluated_count_out is non-NULL, stores the number of evaluations performed
 * during this call.
 */
StatusCode fitness_evaluate_population(Population *pop,
                                       long long *eval_counter,
                                       long long max_evaluations,
                                       int *evaluated_count_out);

/*
 * Return index of the evaluated individual with the lowest conflict count.
 * Returns -1 if pop is NULL, empty, or contains no evaluated individuals.
 */
int fitness_find_best_index(const Population *pop);

/*
 * Compute best, average, and worst conflict counts across evaluated individuals
 * in pop. Returns STATUS_ERR_INVALID_ARG if no individuals are evaluated.
 */
StatusCode fitness_population_stats(const Population *pop,
                                    int *best_out,
                                    double *avg_out,
                                    int *worst_out);

#endif /* FITNESS_H */
