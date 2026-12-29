#include "part_b_internal.h"
#include "representation.h"
#include "initialization.h"
#include "fitness.h"
#include "validator.h"
#include <time.h>

static double now_seconds(void) {
    struct timespec t;
    if (timespec_get(&t, TIME_UTC) != TIME_UTC) return 0.0;
    return (double)t.tv_sec + (double)t.tv_nsec / 1000000000.0;
}

static void finish_time(RunResult *result, double start) {
    double elapsed = now_seconds() - start;
    result->elapsed_seconds = elapsed > 0.0 ? elapsed : 0.0;
}

static StatusCode prepare_run(const GAConfig *cfg, RunResult *result) {
    if (!result) return STATUS_ERR_NULL_PTR;
    *result = (RunResult){0};
    result->best_conflicts = -1;
    result->best_individual.conflicts = -1;
    if (!cfg) {
        result->termination_reason = TERM_INVALID_CONFIG;
        return STATUS_ERR_NULL_PTR;
    }
    result->config = *cfg;
    StatusCode st = config_validate(cfg, NULL, 0);
    if (st == STATUS_ERR_NO_SOLUTION) {
        result->termination_reason = TERM_NO_SOLUTION;
        return STATUS_OK;
    }
    if (st != STATUS_OK) {
        result->termination_reason = TERM_INVALID_CONFIG;
        return st;
    }
    st = run_result_init(result, cfg->board_size);
    result->config = *cfg;
    if (st != STATUS_OK) {
        result->termination_reason = TERM_MEMORY_ERROR;
        return st;
    }
    return STATUS_OK;
}

static StatusCode update_best(RunResult *result, const Individual *candidate) {
    if (!candidate->is_evaluated) return STATUS_ERR_INVALID_ARG;
    if (result->best_conflicts < 0 || candidate->conflicts < result->best_conflicts) {
        StatusCode st = individual_copy(&result->best_individual, candidate);
        if (st != STATUS_OK) return st;
        result->best_conflicts = candidate->conflicts;
    }
    if (result->best_conflicts == 0) {
        ValidationStatus vs = validate_individual_solution(&result->best_individual);
        if (vs != VALID_OK)
            return vs == VALID_ERR_ALLOC ? STATUS_ERR_ALLOC : STATUS_ERR_INVALID_ARG;
        result->solution_found = true;
        result->termination_reason = TERM_SOLUTION_FOUND;
    }
    return STATUS_OK;
}

static StatusCode trivial_run(RunResult *result, ProgressLog *log) {
    StatusCode st = fitness_evaluate_individual(&result->best_individual,
                                                &result->evaluations_performed);
    if (st != STATUS_OK) return st;
    st = update_best(result, &result->best_individual);
    if (st != STATUS_OK) return st;
    result->termination_reason = TERM_TRIVIAL_SOLUTION;
    if (log) {
        GenerationLog entry = {0, 0, 0.0, 0, result->evaluations_performed};
        return progress_log_append(log, &entry);
    }
    return STATUS_OK;
}

static StatusCode process_population(const Population *pop, RunResult *result,
                                     ProgressLog *log, int generation) {
    int best_index = fitness_find_best_index(pop);
    if (best_index < 0) return STATUS_ERR_INVALID_ARG;
    StatusCode st = update_best(result, &pop->individuals[best_index]);
    if (st != STATUS_OK || !log) return st;
    GenerationLog entry = {0};
    entry.generation = generation;
    entry.cumulative_evaluations = result->evaluations_performed;
    st = fitness_population_stats(pop, &entry.best_conflicts, &entry.avg_conflicts,
                                  &entry.worst_conflicts);
    if (st != STATUS_OK) return st;
    return progress_log_append(log, &entry);
}

static void set_error_reason(RunResult *result, StatusCode st) {
    if (st != STATUS_OK) {
        result->solution_found = false;
        result->termination_reason = st == STATUS_ERR_ALLOC ? TERM_MEMORY_ERROR : TERM_INVALID_CONFIG;
    }
}

StatusCode ga_run(const GAConfig *cfg, RunResult *result, ProgressLog *log) {
    double start = now_seconds();
    StatusCode st = prepare_run(cfg, result);
    if (!result) return st;
    if (log) log->count = 0;
    if (st != STATUS_OK || result->termination_reason == TERM_NO_SOLUTION) {
        finish_time(result, start);
        return st;
    }
    if (cfg->board_size == 1) {
        st = trivial_run(result, log);
        set_error_reason(result, st);
        finish_time(result, start);
        return st;
    }
    Population current = {0}, next = {0};
    Rng rng;
    rng_seed(&rng, cfg->seed);
    st = population_init(&current, cfg->population_size, cfg->board_size);
    if (st != STATUS_OK) goto cleanup;
    st = init_population(&current, &rng);
    if (st != STATUS_OK) goto cleanup;
    st = evaluate_until_stop(&current, &result->evaluations_performed, cfg->max_evaluations);
    if (st != STATUS_OK) goto cleanup;
    st = process_population(&current, result, log, 0);
    if (st != STATUS_OK) goto cleanup;

    while (!result->solution_found &&
           result->evaluations_performed < cfg->max_evaluations &&
           result->generations_completed < cfg->max_generations) {
        st = replacement_next_generation(&current, &next, cfg, &rng,
                                         &result->evaluations_performed);
        if (st != STATUS_OK) goto cleanup;
        ++result->generations_completed;
        st = process_population(&next, result, log, result->generations_completed);
        if (st != STATUS_OK) goto cleanup;
        population_free(&current);
        current = next;
        next = (Population){0};
    }
    if (!result->solution_found) {
        result->termination_reason =
            result->evaluations_performed >= cfg->max_evaluations ?
            TERM_MAX_EVALUATIONS : TERM_MAX_GENERATIONS;
    }

cleanup:
    population_free(&current);
    population_free(&next);
    set_error_reason(result, st);
    finish_time(result, start);
    return st;
}

StatusCode random_search_run(const GAConfig *cfg, RunResult *result) {
    double start = now_seconds();
    StatusCode st = prepare_run(cfg, result);
    if (!result) return st;
    if (st != STATUS_OK || result->termination_reason == TERM_NO_SOLUTION) {
        finish_time(result, start);
        return st;
    }
    if (cfg->board_size == 1) {
        st = trivial_run(result, NULL);
        set_error_reason(result, st);
        finish_time(result, start);
        return st;
    }
    Individual candidate = {0};
    Rng rng;
    rng_seed(&rng, cfg->seed);
    st = individual_init(&candidate, cfg->board_size);
    if (st != STATUS_OK) goto cleanup;
    while (result->evaluations_performed < cfg->max_evaluations && !result->solution_found) {
        st = init_individual_permutation(&candidate, &rng);
        if (st != STATUS_OK) break;
        st = fitness_evaluate_individual(&candidate, &result->evaluations_performed);
        if (st != STATUS_OK) break;
        st = update_best(result, &candidate);
        if (st != STATUS_OK) break;
    }
    if (st == STATUS_OK && !result->solution_found)
        result->termination_reason = TERM_MAX_EVALUATIONS;
cleanup:
    individual_free(&candidate);
    set_error_reason(result, st);
    finish_time(result, start);
    return st;
}
