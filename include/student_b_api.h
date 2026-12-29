#ifndef STUDENT_B_API_H
#define STUDENT_B_API_H

/*
 * Shared interface contract for Student B's modules:
 *   - Crossover (OX / PMX)
 *   - Mutation (Swap / Inversion)
 *   - Generational Replacement with Elitism
 *   - Progress Logging (CSV export)
 *   - Integrated GA Solver, Random Search Baseline, and Batch Experiments
 *
 * NOTE: This header defines the agreed API signatures using Part A types
 * (ga_types.h, rng.h). Student B provides the corresponding .c implementations
 * during integration. Student A's standalone binaries do not link these symbols.
 */

#include "ga_types.h"
#include "rng.h"

/* --- Crossover (src/crossover.c) --- */
/* Children must be pre-initialized with separate gene buffers of the same size. */
StatusCode crossover_ox(const Individual *parent1,
                        const Individual *parent2,
                        Individual *child1,
                        Individual *child2,
                        Rng *rng);

StatusCode crossover_pmx(const Individual *parent1,
                         const Individual *parent2,
                         Individual *child1,
                         Individual *child2,
                         Rng *rng);

StatusCode crossover_apply(const Individual *parent1,
                           const Individual *parent2,
                           Individual *child1,
                           Individual *child2,
                           const GAConfig *cfg,
                           Rng *rng);

/* --- Mutation (src/mutation.c) --- */
StatusCode mutation_swap(Individual *ind, Rng *rng);
StatusCode mutation_inversion(Individual *ind, Rng *rng);
StatusCode mutation_apply(Individual *ind, const GAConfig *cfg, Rng *rng);

/* --- Replacement & Elitism (src/replacement.c) --- */
/* next_pop must be zero-initialized or own a separate population. On success it
 * owns the new population; terminal generations may be partially evaluated. */
StatusCode replacement_next_generation(const Population *current_pop,
                                       Population *next_pop,
                                       const GAConfig *cfg,
                                       Rng *rng,
                                       long long *eval_counter);

/* --- Logging (src/logging.c) --- */
typedef struct {
    GenerationLog *entries;
    size_t count;
    size_t capacity;
} ProgressLog;

StatusCode progress_log_init(ProgressLog *log, size_t initial_capacity);
StatusCode progress_log_append(ProgressLog *log, const GenerationLog *entry);
StatusCode progress_log_export_csv(const ProgressLog *log, const char *filename);
void progress_log_free(ProgressLog *log);

/* --- Solvers & Experiments (src/ga_solver.c, src/batch_experiments.c) --- */
/* Pass a fresh/zeroed RunResult (free previous results first). log may be NULL
 * or an initialized ProgressLog; logs are reset per run. Caller frees outputs.
 * An impossible board (N=2 or 3) is a normal reported outcome, not an API error. */
StatusCode ga_run(const GAConfig *cfg, RunResult *result, ProgressLog *log);
StatusCode random_search_run(const GAConfig *cfg, RunResult *result);

typedef struct {
    const int *board_sizes;
    size_t num_board_sizes;
    int repetitions;
    uint64_t base_seed;
    const GAConfig *configs;
    size_t num_configs;
    const long long *eval_budgets;
    bool include_random_search;
    const char *output_csv_path;
} BatchConfig;

StatusCode batch_run_experiments(const BatchConfig *batch_cfg);

#endif /* STUDENT_B_API_H */
