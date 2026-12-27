#include "fitness.h"

int fitness_count_conflicts(const int *genes, int board_size) {
    int i;
    int j;
    int row_diff;
    int col_diff;
    int conflicts = 0;

    if (genes == NULL || board_size < 1) {
        return -1;
    }

    /* Count each conflicting pair once by checking only i < j */
    for (i = 0; i < board_size; ++i) {
        for (j = i + 1; j < board_size; ++j) {
            row_diff = genes[i] - genes[j];
            if (row_diff < 0) {
                row_diff = -row_diff;
            }
            col_diff = j - i;
            if (row_diff == col_diff) {
                ++conflicts;
            }
        }
    }

    return conflicts;
}

StatusCode fitness_evaluate_individual(Individual *ind, long long *eval_counter) {
    int conflicts;

    if (ind == NULL || ind->genes == NULL) {
        return STATUS_ERR_NULL_PTR;
    }

    conflicts = fitness_count_conflicts(ind->genes, ind->board_size);
    if (conflicts < 0) {
        return STATUS_ERR_INVALID_BOARD_SIZE;
    }

    ind->conflicts = conflicts;
    ind->is_evaluated = true;
    if (eval_counter != NULL) {
        ++(*eval_counter);
    }

    return STATUS_OK;
}

StatusCode fitness_evaluate_population(Population *pop,
                                       long long *eval_counter,
                                       long long max_evaluations,
                                       int *evaluated_count_out) {
    int i;
    int evaluated_now = 0;
    StatusCode st;

    if (evaluated_count_out != NULL) {
        *evaluated_count_out = 0;
    }

    if (pop == NULL || pop->individuals == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (pop->size < 1) {
        return STATUS_ERR_INVALID_ARG;
    }

    for (i = 0; i < pop->size; ++i) {
        if (pop->individuals[i].is_evaluated) {
            continue;
        }
        if (eval_counter != NULL && max_evaluations > 0LL &&
            *eval_counter >= max_evaluations) {
            break;
        }
        st = fitness_evaluate_individual(&pop->individuals[i], eval_counter);
        if (st != STATUS_OK) {
            if (evaluated_count_out != NULL) {
                *evaluated_count_out = evaluated_now;
            }
            return st;
        }
        ++evaluated_now;
    }

    if (evaluated_count_out != NULL) {
        *evaluated_count_out = evaluated_now;
    }
    return STATUS_OK;
}

int fitness_find_best_index(const Population *pop) {
    int i;
    int best_idx = -1;
    int best_conflicts = 0;

    if (pop == NULL || pop->individuals == NULL || pop->size < 1) {
        return -1;
    }

    for (i = 0; i < pop->size; ++i) {
        if (!pop->individuals[i].is_evaluated) {
            continue;
        }
        if (best_idx == -1 || pop->individuals[i].conflicts < best_conflicts) {
            best_idx = i;
            best_conflicts = pop->individuals[i].conflicts;
        }
    }

    return best_idx;
}

StatusCode fitness_population_stats(const Population *pop,
                                    int *best_out,
                                    double *avg_out,
                                    int *worst_out) {
    int i;
    int count = 0;
    int best = 0;
    int worst = 0;
    double sum = 0.0;

    if (pop == NULL || pop->individuals == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (pop->size < 1) {
        return STATUS_ERR_INVALID_ARG;
    }

    for (i = 0; i < pop->size; ++i) {
        int c;
        if (!pop->individuals[i].is_evaluated) {
            continue;
        }
        c = pop->individuals[i].conflicts;
        if (count == 0) {
            best = c;
            worst = c;
        } else {
            if (c < best) {
                best = c;
            }
            if (c > worst) {
                worst = c;
            }
        }
        sum += (double)c;
        ++count;
    }

    if (count == 0) {
        return STATUS_ERR_INVALID_ARG;
    }

    if (best_out != NULL) {
        *best_out = best;
    }
    if (avg_out != NULL) {
        *avg_out = sum / (double)count;
    }
    if (worst_out != NULL) {
        *worst_out = worst;
    }
    return STATUS_OK;
}
