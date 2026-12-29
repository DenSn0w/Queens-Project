#include "student_b_api.h"
#include "representation.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Same seed per (board, repetition) for all methods, deterministically derived
 * with the shared PRNG. GA and random search use the same evaluation budget. */
static StatusCode validate_batch(const BatchConfig *b) {
    if (!b || !b->board_sizes || !b->configs || !b->eval_budgets || !b->output_csv_path)
        return STATUS_ERR_NULL_PTR;
    if (!b->num_board_sizes || !b->num_configs || b->repetitions < 1 || !*b->output_csv_path)
        return STATUS_ERR_INVALID_ARG;
    for (size_t n = 0; n < b->num_board_sizes; ++n) {
        if (b->eval_budgets[n] < 1) return STATUS_ERR_INVALID_CONFIG;
        for (size_t c = 0; c < b->num_configs; ++c) {
            GAConfig cfg = b->configs[c];
            cfg.board_size = b->board_sizes[n];
            cfg.max_evaluations = b->eval_budgets[n];
            StatusCode st = config_validate(&cfg, NULL, 0);
            if (st != STATUS_OK && st != STATUS_ERR_NO_SOLUTION) return st;
        }
    }
    return STATUS_OK;
}

static bool write_result(FILE *f, const char *algorithm, size_t config_id, int repetition,
                         const RunResult *r) {
    const GAConfig *c = &r->config;
    if (fprintf(f, "%s,%zu,%d,%d,%" PRIu64 ",%d,%d,%lld,",
                algorithm, config_id, repetition, c->board_size, c->seed,
                c->population_size, c->max_generations, c->max_evaluations) < 0)
        return false;
    if (config_id == 0) {
        if (fprintf(f, ",,,,,,,,") < 0) return false;
    } else {
        if (fprintf(f, "%s,%d,%.6f,%s,%.6f,%s,%.6f,%d,",
                    selection_method_to_string(c->selection_method), c->tournament_size,
                    c->rank_selection_pressure, c->crossover_method == CROSSOVER_OX ? "OX" : "PMX",
                    c->crossover_prob, mutation_method_to_string(c->mutation_method),
                    c->mutation_prob, c->elite_count) < 0) return false;
    }
    if (fprintf(f, "%d,%d,%d,%d,%lld,%.9f,\"",
                r->solution_found ? 1 : 0, (int)r->termination_reason, r->best_conflicts,
                r->generations_completed, r->evaluations_performed, r->elapsed_seconds) < 0)
        return false;
    if (r->best_conflicts >= 0) {
        for (int i = 0; i < r->best_individual.board_size; ++i)
            if (fprintf(f, "%s%d", i ? " " : "", r->best_individual.genes[i]) < 0)
                return false;
    }
    return fprintf(f, "\"\n") >= 0;
}

StatusCode batch_run_experiments(const BatchConfig *b) {
    StatusCode st = validate_batch(b);
    if (st != STATUS_OK) return st;
    size_t len = strlen(b->output_csv_path);
    const char suffix[] = ".progress.csv";
    if (len > SIZE_MAX - sizeof(suffix)) return STATUS_ERR_ALLOC;
    char *path = malloc(len + sizeof(suffix));
    if (!path) return STATUS_ERR_ALLOC;
    memcpy(path, b->output_csv_path, len + 1);
    if (len >= 4 && strcmp(path + len - 4, ".csv") == 0) len -= 4;
    memcpy(path + len, suffix, sizeof(suffix));

    FILE *summary = fopen(b->output_csv_path, "w");
    FILE *progress = summary ? fopen(path, "w") : NULL;
    free(path);
    if (!summary || !progress) {
        if (summary) fclose(summary);
        return STATUS_ERR_IO;
    }
    if (fprintf(summary, "algorithm,configuration_id,repetition,board_size,seed,population_size,"
                         "max_generations,max_evaluations,selection,tournament_size,rank_pressure,"
                         "crossover,crossover_prob,mutation,mutation_prob,elite_count,solution_found,"
                         "termination_reason,best_conflicts,generations_completed,evaluations,"
                         "elapsed_seconds,best_chromosome\n") < 0 ||
        fprintf(progress, "configuration_id,board_size,repetition,seed,generation,best_conflicts,"
                          "avg_conflicts,worst_conflicts,cumulative_evaluations\n") < 0) {
        st = STATUS_ERR_IO;
        goto cleanup;
    }
    Rng seeds;
    rng_seed(&seeds, b->base_seed);
    for (size_t n = 0; n < b->num_board_sizes; ++n) {
        for (int rep = 0; rep < b->repetitions; ++rep) {
            uint64_t seed = rng_next_u64(&seeds);
            for (size_t c = 0; c < b->num_configs + (b->include_random_search ? 1U : 0U); ++c) {
                bool baseline = c == b->num_configs;
                GAConfig cfg = b->configs[baseline ? 0 : c];
                cfg.board_size = b->board_sizes[n];
                cfg.max_evaluations = b->eval_budgets[n];
                cfg.seed = seed;
                RunResult result = {0};
                ProgressLog log = {0};
                st = baseline ? random_search_run(&cfg, &result) : ga_run(&cfg, &result, &log);
                if (st == STATUS_OK && !write_result(summary, baseline ? "Random search" : "GA",
                                                    baseline ? 0 : c + 1, rep + 1, &result))
                    st = STATUS_ERR_IO;
                for (size_t i = 0; st == STATUS_OK && i < log.count; ++i) {
                    const GenerationLog *e = &log.entries[i];
                    if (fprintf(progress, "%zu,%d,%d,%" PRIu64 ",%d,%d,%.6f,%d,%lld\n",
                                c + 1, cfg.board_size, rep + 1, seed, e->generation,
                                e->best_conflicts, e->avg_conflicts, e->worst_conflicts,
                                e->cumulative_evaluations) < 0) st = STATUS_ERR_IO;
                }
                run_result_free(&result);
                progress_log_free(&log);
                if (st != STATUS_OK) goto cleanup;
            }
        }
    }
cleanup:
    if (fclose(summary) != 0) st = STATUS_ERR_IO;
    if (fclose(progress) != 0) st = STATUS_ERR_IO;
    return st;
}
