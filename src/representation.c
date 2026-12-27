#include "representation.h"

#include <limits.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static void set_err_msg(char *err_buf, size_t err_buf_size, const char *fmt, ...) {
    va_list args;

    if (err_buf == NULL || err_buf_size == 0U || fmt == NULL) {
        return;
    }

    va_start(args, fmt);
    (void)vsnprintf(err_buf, err_buf_size, fmt, args);
    va_end(args);
}

BoardCase board_classify_size(int n) {
    if (n < NQUEENS_MIN_BOARD_SIZE || n > NQUEENS_MAX_BOARD_SIZE) {
        return BOARD_CASE_INVALID;
    }
    if (n == 1) {
        return BOARD_CASE_TRIVIAL;
    }
    if (n == 2 || n == 3) {
        return BOARD_CASE_NO_SOLUTION;
    }
    return BOARD_CASE_SOLVABLE;
}

const char *board_case_description(BoardCase board_case) {
    switch (board_case) {
        case BOARD_CASE_INVALID:
            return "Invalid board size (must be between 1 and 256).";
        case BOARD_CASE_TRIVIAL:
            return "Trivial solution: a 1x1 board always has [0] with 0 conflicts.";
        case BOARD_CASE_NO_SOLUTION:
            return "No solution exists mathematically for N = 2 or N = 3.";
        case BOARD_CASE_SOLVABLE:
            return "Solvable N-Queens instance (at least one valid solution exists).";
        default:
            return "Unknown board case.";
    }
}

const char *status_code_to_string(StatusCode code) {
    switch (code) {
        case STATUS_OK:
            return "OK";
        case STATUS_ERR_NULL_PTR:
            return "Null pointer argument";
        case STATUS_ERR_ALLOC:
            return "Memory allocation failure";
        case STATUS_ERR_INVALID_BOARD_SIZE:
            return "Invalid board size";
        case STATUS_ERR_NO_SOLUTION:
            return "No solution exists for this board size";
        case STATUS_ERR_INVALID_CONFIG:
            return "Invalid GA configuration";
        case STATUS_ERR_INVALID_ARG:
            return "Invalid argument";
        case STATUS_ERR_IO:
            return "I/O error";
        default:
            return "Unknown status code";
    }
}

const char *selection_method_to_string(SelectionMethod method) {
    switch (method) {
        case SELECTION_TOURNAMENT:
            return "Tournament";
        case SELECTION_RANK:
            return "Rank-based";
        default:
            return "Unknown";
    }
}

const char *crossover_method_to_string(CrossoverMethod method) {
    switch (method) {
        case CROSSOVER_OX:
            return "Order Crossover (OX)";
        case CROSSOVER_PMX:
            return "Partially Mapped Crossover (PMX)";
        default:
            return "Unknown";
    }
}

const char *mutation_method_to_string(MutationMethod method) {
    switch (method) {
        case MUTATION_SWAP:
            return "Swap";
        case MUTATION_INVERSION:
            return "Inversion";
        default:
            return "Unknown";
    }
}

const char *termination_reason_to_string(TerminationReason reason) {
    switch (reason) {
        case TERM_NOT_FINISHED:
            return "Not finished";
        case TERM_SOLUTION_FOUND:
            return "Valid solution found";
        case TERM_TRIVIAL_SOLUTION:
            return "Trivial solution (N = 1)";
        case TERM_MAX_GENERATIONS:
            return "Maximum generations reached";
        case TERM_MAX_EVALUATIONS:
            return "Maximum fitness evaluations reached";
        case TERM_NO_SOLUTION:
            return "No solution exists (N = 2 or N = 3)";
        case TERM_INVALID_CONFIG:
            return "Invalid configuration";
        case TERM_MEMORY_ERROR:
            return "Memory allocation error";
        default:
            return "Unknown";
    }
}

StatusCode individual_init(Individual *ind, int board_size) {
    int i;

    if (ind == NULL) {
        return STATUS_ERR_NULL_PTR;
    }

    ind->genes = NULL;
    ind->board_size = 0;
    ind->conflicts = -1;
    ind->is_evaluated = false;

    if (board_size < NQUEENS_MIN_BOARD_SIZE || board_size > NQUEENS_MAX_BOARD_SIZE) {
        return STATUS_ERR_INVALID_BOARD_SIZE;
    }

    ind->genes = (int *)calloc((size_t)board_size, sizeof(int));
    if (ind->genes == NULL) {
        return STATUS_ERR_ALLOC;
    }

    for (i = 0; i < board_size; ++i) {
        ind->genes[i] = i;
    }
    ind->board_size = board_size;
    return STATUS_OK;
}

void individual_free(Individual *ind) {
    if (ind == NULL) {
        return;
    }
    free(ind->genes);
    ind->genes = NULL;
    ind->board_size = 0;
    ind->conflicts = -1;
    ind->is_evaluated = false;
}

StatusCode individual_copy(Individual *dst, const Individual *src) {
    int *new_genes;

    if (dst == NULL || src == NULL || src->genes == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (src->board_size < NQUEENS_MIN_BOARD_SIZE || src->board_size > NQUEENS_MAX_BOARD_SIZE) {
        return STATUS_ERR_INVALID_BOARD_SIZE;
    }
    if (dst == src) {
        return STATUS_OK;
    }

    /* Reallocate into a temporary pointer so dst stays intact on failure */
    if (dst->genes == NULL || dst->board_size != src->board_size) {
        new_genes = (int *)malloc((size_t)src->board_size * sizeof(int));
        if (new_genes == NULL) {
            return STATUS_ERR_ALLOC;
        }
        free(dst->genes);
        dst->genes = new_genes;
        dst->board_size = src->board_size;
    }

    memcpy(dst->genes, src->genes, (size_t)src->board_size * sizeof(int));
    dst->conflicts = src->conflicts;
    dst->is_evaluated = src->is_evaluated;
    return STATUS_OK;
}

StatusCode population_init(Population *pop, int size, int board_size) {
    int i;
    int j;
    StatusCode st;

    if (pop == NULL) {
        return STATUS_ERR_NULL_PTR;
    }

    pop->individuals = NULL;
    pop->size = 0;
    pop->board_size = 0;

    if (size < 1) {
        return STATUS_ERR_INVALID_ARG;
    }
    if (board_size < NQUEENS_MIN_BOARD_SIZE || board_size > NQUEENS_MAX_BOARD_SIZE) {
        return STATUS_ERR_INVALID_BOARD_SIZE;
    }
    if ((size_t)size > SIZE_MAX / sizeof(Individual)) {
        return STATUS_ERR_ALLOC;
    }

    pop->individuals = (Individual *)calloc((size_t)size, sizeof(Individual));
    if (pop->individuals == NULL) {
        return STATUS_ERR_ALLOC;
    }

    for (i = 0; i < size; ++i) {
        st = individual_init(&pop->individuals[i], board_size);
        if (st != STATUS_OK) {
            for (j = 0; j < i; ++j) {
                individual_free(&pop->individuals[j]);
            }
            free(pop->individuals);
            pop->individuals = NULL;
            return st;
        }
    }

    pop->size = size;
    pop->board_size = board_size;
    return STATUS_OK;
}

void population_free(Population *pop) {
    int i;

    if (pop == NULL) {
        return;
    }
    if (pop->individuals != NULL) {
        for (i = 0; i < pop->size; ++i) {
            individual_free(&pop->individuals[i]);
        }
        free(pop->individuals);
    }
    pop->individuals = NULL;
    pop->size = 0;
    pop->board_size = 0;
}

StatusCode population_copy(Population *dst, const Population *src) {
    Population temp;
    int i;
    StatusCode st;

    if (dst == NULL || src == NULL || src->individuals == NULL) {
        return STATUS_ERR_NULL_PTR;
    }
    if (dst == src) {
        return STATUS_OK;
    }
    if (src->size < 1) {
        return STATUS_ERR_INVALID_ARG;
    }

    st = population_init(&temp, src->size, src->board_size);
    if (st != STATUS_OK) {
        return st;
    }

    for (i = 0; i < src->size; ++i) {
        st = individual_copy(&temp.individuals[i], &src->individuals[i]);
        if (st != STATUS_OK) {
            population_free(&temp);
            return st;
        }
    }

    population_free(dst);
    *dst = temp;
    return STATUS_OK;
}

StatusCode run_result_init(RunResult *res, int board_size) {
    StatusCode st;

    if (res == NULL) {
        return STATUS_ERR_NULL_PTR;
    }

    memset(res, 0, sizeof(*res));
    res->termination_reason = TERM_NOT_FINISHED;
    res->best_conflicts = -1;

    st = individual_init(&res->best_individual, board_size);
    if (st != STATUS_OK) {
        return st;
    }
    return STATUS_OK;
}

void run_result_free(RunResult *res) {
    if (res == NULL) {
        return;
    }
    individual_free(&res->best_individual);
    memset(res, 0, sizeof(*res));
    res->termination_reason = TERM_NOT_FINISHED;
    res->best_conflicts = -1;
}

GAConfig config_create_default(int board_size) {
    GAConfig cfg;

    cfg.board_size = board_size;
    cfg.population_size = 100;
    cfg.max_generations = 1000;
    cfg.max_evaluations = 100000LL;
    cfg.selection_method = SELECTION_TOURNAMENT;
    cfg.tournament_size = 3;
    cfg.rank_selection_pressure = 1.5;
    cfg.crossover_method = CROSSOVER_OX;
    cfg.crossover_prob = 0.85;
    cfg.mutation_method = MUTATION_SWAP;
    cfg.mutation_prob = 0.15;
    cfg.elite_count = 2;
    cfg.seed = 42ULL;

    return cfg;
}

StatusCode config_validate(const GAConfig *cfg, char *err_buf, size_t err_buf_size) {
    BoardCase board_case;

    if (err_buf != NULL && err_buf_size > 0U) {
        err_buf[0] = '\0';
    }

    if (cfg == NULL) {
        set_err_msg(err_buf, err_buf_size, "Configuration pointer is NULL.");
        return STATUS_ERR_NULL_PTR;
    }

    board_case = board_classify_size(cfg->board_size);
    if (board_case == BOARD_CASE_INVALID) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Board size %d is invalid; supported range is %d..%d.",
                    cfg->board_size,
                    NQUEENS_MIN_BOARD_SIZE,
                    NQUEENS_MAX_BOARD_SIZE);
        return STATUS_ERR_INVALID_BOARD_SIZE;
    }
    if (board_case == BOARD_CASE_NO_SOLUTION) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Board size %d has no valid N-Queens solution.",
                    cfg->board_size);
        return STATUS_ERR_NO_SOLUTION;
    }

    if (cfg->population_size < 2) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Population size (%d) must be at least 2.",
                    cfg->population_size);
        return STATUS_ERR_INVALID_CONFIG;
    }
    if (cfg->max_generations < 1) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Maximum generations (%d) must be positive.",
                    cfg->max_generations);
        return STATUS_ERR_INVALID_CONFIG;
    }
    if (cfg->max_evaluations < 1LL) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Maximum fitness evaluations (%lld) must be positive.",
                    cfg->max_evaluations);
        return STATUS_ERR_INVALID_CONFIG;
    }

    if (cfg->selection_method != SELECTION_TOURNAMENT &&
        cfg->selection_method != SELECTION_RANK) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Unknown selection method (%d).",
                    (int)cfg->selection_method);
        return STATUS_ERR_INVALID_CONFIG;
    }
    if (cfg->selection_method == SELECTION_TOURNAMENT) {
        if (cfg->tournament_size < 2 || cfg->tournament_size > cfg->population_size) {
            set_err_msg(err_buf,
                        err_buf_size,
                        "Tournament size (%d) must be in [2, population_size (%d)].",
                        cfg->tournament_size,
                        cfg->population_size);
            return STATUS_ERR_INVALID_CONFIG;
        }
    }
    if (cfg->selection_method == SELECTION_RANK) {
        if (!(cfg->rank_selection_pressure >= 1.0 && cfg->rank_selection_pressure <= 2.0)) {
            set_err_msg(err_buf,
                        err_buf_size,
                        "Rank selection pressure (%.3f) must be in [1.0, 2.0].",
                        cfg->rank_selection_pressure);
            return STATUS_ERR_INVALID_CONFIG;
        }
    }

    if (cfg->crossover_method != CROSSOVER_OX &&
        cfg->crossover_method != CROSSOVER_PMX) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Unknown crossover method (%d).",
                    (int)cfg->crossover_method);
        return STATUS_ERR_INVALID_CONFIG;
    }
    if (!(cfg->crossover_prob >= 0.0 && cfg->crossover_prob <= 1.0)) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Crossover probability (%.3f) must be in [0.0, 1.0].",
                    cfg->crossover_prob);
        return STATUS_ERR_INVALID_CONFIG;
    }

    if (cfg->mutation_method != MUTATION_SWAP &&
        cfg->mutation_method != MUTATION_INVERSION) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Unknown mutation method (%d).",
                    (int)cfg->mutation_method);
        return STATUS_ERR_INVALID_CONFIG;
    }
    if (!(cfg->mutation_prob >= 0.0 && cfg->mutation_prob <= 1.0)) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Mutation probability (%.3f) must be in [0.0, 1.0].",
                    cfg->mutation_prob);
        return STATUS_ERR_INVALID_CONFIG;
    }

    if (cfg->elite_count < 0 || cfg->elite_count >= cfg->population_size) {
        set_err_msg(err_buf,
                    err_buf_size,
                    "Elite count (%d) must be nonnegative and smaller than population size (%d).",
                    cfg->elite_count,
                    cfg->population_size);
        return STATUS_ERR_INVALID_CONFIG;
    }

    return STATUS_OK;
}

void board_print(FILE *out, const int *genes, int board_size) {
    int col;
    int row;

    if (out == NULL) {
        out = stdout;
    }
    if (genes == NULL || board_size < 1) {
        fprintf(out, "(empty board)\n");
        return;
    }

    fprintf(out, "Chromosome [col -> row]: [");
    for (col = 0; col < board_size; ++col) {
        if (col > 0) {
            fprintf(out, ", ");
        }
        fprintf(out, "%d", genes[col]);
    }
    fprintf(out, "]\n");

    if (board_size <= NQUEENS_BOARD_DISPLAY_LIMIT) {
        for (row = 0; row < board_size; ++row) {
            fprintf(out, "%2d |", row);
            for (col = 0; col < board_size; ++col) {
                fprintf(out, " %c", (genes[col] == row) ? 'Q' : '.');
            }
            fprintf(out, "\n");
        }
        fprintf(out, "   +");
        for (col = 0; col < board_size; ++col) {
            fprintf(out, "--");
        }
        fprintf(out, "\n    ");
        for (col = 0; col < board_size; ++col) {
            fprintf(out, "%2d", col);
        }
        fprintf(out, "\n");
    } else {
        fprintf(out, "Queen coordinates (col, row):\n");
        for (col = 0; col < board_size; ++col) {
            fprintf(out, "  (%2d, %2d)", col, genes[col]);
            if ((col + 1) % 8 == 0 || col == board_size - 1) {
                fprintf(out, "\n");
            }
        }
    }
}

void run_result_print(FILE *out, const RunResult *res) {
    if (out == NULL) {
        out = stdout;
    }
    if (res == NULL) {
        fprintf(out, "(null RunResult)\n");
        return;
    }

    fprintf(out, "=== Run Result ===\n");
    fprintf(out, "Solution found       : %s\n", res->solution_found ? "YES" : "NO");
    fprintf(out, "Termination reason   : %s\n",
            termination_reason_to_string(res->termination_reason));
    fprintf(out, "Best conflict count  : %d\n", res->best_conflicts);
    fprintf(out, "Generations completed: %d\n", res->generations_completed);
    fprintf(out, "Fitness evaluations  : %lld\n", res->evaluations_performed);
    fprintf(out, "Elapsed time         : %.6f s\n", res->elapsed_seconds);
    fprintf(out, "Configuration        : N=%d, pop=%d, max_gen=%d, max_eval=%lld, "
                 "selection=%s (k=%d, s=%.2f), crossover=%s (pc=%.2f), "
                 "mutation=%s (pm=%.2f), elite=%d, seed=%llu\n",
            res->config.board_size,
            res->config.population_size,
            res->config.max_generations,
            res->config.max_evaluations,
            selection_method_to_string(res->config.selection_method),
            res->config.tournament_size,
            res->config.rank_selection_pressure,
            crossover_method_to_string(res->config.crossover_method),
            res->config.crossover_prob,
            mutation_method_to_string(res->config.mutation_method),
            res->config.mutation_prob,
            res->config.elite_count,
            (unsigned long long)res->config.seed);

    if (!res->solution_found &&
        res->termination_reason != TERM_NO_SOLUTION &&
        res->termination_reason != TERM_INVALID_CONFIG &&
        res->termination_reason != TERM_MEMORY_ERROR) {
        fprintf(out,
                "Note: This was an unsuccessful search under the specified limits. "
                "It does NOT prove that no solution exists for N = %d.\n",
                res->config.board_size);
    }

    if (res->best_individual.genes != NULL && res->best_individual.board_size > 0) {
        board_print(out, res->best_individual.genes, res->best_individual.board_size);
    }
}
