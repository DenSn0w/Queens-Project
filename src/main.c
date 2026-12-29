#include "student_b_api.h"
#include "representation.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SIZES 256

static void usage(const char *name) {
    printf("N-Queens GA solver (C11)\n"
           "Usage: %s ga|random|batch [options]\n"
           "GA/random: --n N --seed S --population P --generations G --budget E\n"
           "           --selection tournament|rank --tournament K --rank-pressure S\n"
           "           --crossover ox|pmx --pc RATE --mutation swap|inversion\n"
           "           --pm RATE --elite E --log FILE (GA only)\n"
           "Batch: --sizes 4,8,16,32 --budgets 10000,20000,50000,100000\n"
           "       --repetitions 10 --seed 42 --configs A,B,C,D --output results.csv\n"
           "       --population P --generations G --tournament K --rank-pressure S\n"
           "       --crossover ox|pmx --pc RATE --elite E --no-random\n"
           "       --pm RATE (baseline mutation rate; C=half, D=double, <=0.5)\n"
           "Defaults: N=8, P=100, G=1000 (batch: 100000), E=100000, seed=42,\n"
           "          tournament k=3, rank pressure=1.5, OX pc=0.85, swap pm=0.15\n"
           "          (batch pm=0.10), elite=2. Batch includes random search.\n", name);
}

static bool parse_ll(const char *s, long long *out) {
    char *end;
    errno = 0;
    long long v = strtoll(s, &end, 10);
    if (errno || end == s || *end) return false;
    *out = v;
    return true;
}
static bool parse_int(const char *s, int *out) {
    long long v;
    if (!parse_ll(s, &v) || v < INT_MIN || v > INT_MAX) return false;
    *out = (int)v;
    return true;
}
static bool parse_seed(const char *s, uint64_t *out) {
    char *end;
    if (*s == '-') return false;
    errno = 0;
    uintmax_t v = strtoumax(s, &end, 10);
    if (errno || end == s || *end || v > UINT64_MAX) return false;
    *out = (uint64_t)v;
    return true;
}
static bool parse_double(const char *s, double *out) {
    char *end;
    errno = 0;
    double v = strtod(s, &end);
    if (errno || end == s || *end || !(v >= 0.0 && v <= 2.0)) return false;
    *out = v;
    return true;
}
static bool parse_list(const char *s, long long *values, size_t *count) {
    size_t n = 0;
    while (*s) {
        char *end;
        errno = 0;
        long long v = strtoll(s, &end, 10);
        if (errno || end == s || v < 1 || n == MAX_SIZES) return false;
        values[n++] = v;
        if (!*end) { *count = n; return true; }
        if (*end != ',' || !end[1]) return false;
        s = end + 1;
    }
    return false;
}

int main(int argc, char **argv) {
    if (argc == 1 || !strcmp(argv[1], "--help") || !strcmp(argv[1], "help")) {
        usage(argv[0]);
        return 0;
    }
    bool batch = !strcmp(argv[1], "batch");
    bool random = !strcmp(argv[1], "random");
    if (!batch && !random && strcmp(argv[1], "ga")) {
        usage(argv[0]);
        return 2;
    }
    GAConfig cfg = config_create_default(8);
    const char *log_path = "progress.csv";
    const char *output = "results.csv";
    const char *labels = "A,B,C,D";
    int reps = 10;
    bool include_random = true;
    long long sizes_raw[MAX_SIZES] = {4, 8, 16, 32};
    long long budgets[MAX_SIZES] = {10000, 20000, 50000, 100000};
    size_t n_sizes = 4, n_budgets = 4;
    bool budget_set = false;
    if (batch) { cfg.max_generations = 100000; cfg.mutation_prob = 0.10; }
    for (int i = 2; i < argc; ++i) {
        const char *key = argv[i];
        if (batch && !strcmp(key, "--no-random")) { include_random = false; continue; }
        if (i + 1 >= argc) { fprintf(stderr, "Missing value: %s\n", key); return 2; }
        const char *value = argv[++i];
        bool ok = true;
        if (!strcmp(key, "--seed")) ok = parse_seed(value, &cfg.seed);
        else if (!strcmp(key, "--population")) ok = parse_int(value, &cfg.population_size);
        else if (!strcmp(key, "--generations")) ok = parse_int(value, &cfg.max_generations);
        else if (!strcmp(key, "--tournament")) ok = parse_int(value, &cfg.tournament_size);
        else if (!strcmp(key, "--rank-pressure")) ok = parse_double(value, &cfg.rank_selection_pressure);
        else if (!strcmp(key, "--elite")) ok = parse_int(value, &cfg.elite_count);
        else if (!strcmp(key, "--pc")) ok = parse_double(value, &cfg.crossover_prob);
        else if (!strcmp(key, "--pm")) ok = parse_double(value, &cfg.mutation_prob);
        else if (!strcmp(key, "--crossover")) {
            if (!strcmp(value, "ox")) cfg.crossover_method = CROSSOVER_OX;
            else if (!strcmp(value, "pmx")) cfg.crossover_method = CROSSOVER_PMX;
            else ok = false;
        } else if (!batch && !strcmp(key, "--n")) ok = parse_int(value, &cfg.board_size);
        else if (!batch && !strcmp(key, "--budget")) ok = parse_ll(value, &cfg.max_evaluations);
        else if (!batch && !random && !strcmp(key, "--log")) log_path = value;
        else if (!batch && !strcmp(key, "--selection")) {
            if (!strcmp(value, "tournament")) cfg.selection_method = SELECTION_TOURNAMENT;
            else if (!strcmp(value, "rank")) cfg.selection_method = SELECTION_RANK;
            else ok = false;
        } else if (!batch && !strcmp(key, "--mutation")) {
            if (!strcmp(value, "swap")) cfg.mutation_method = MUTATION_SWAP;
            else if (!strcmp(value, "inversion")) cfg.mutation_method = MUTATION_INVERSION;
            else ok = false;
        } else if (batch && !strcmp(key, "--sizes")) ok = parse_list(value, sizes_raw, &n_sizes);
        else if (batch && !strcmp(key, "--budgets")) {
            ok = parse_list(value, budgets, &n_budgets);
            budget_set = true;
        } else if (batch && !strcmp(key, "--repetitions")) ok = parse_int(value, &reps);
        else if (batch && !strcmp(key, "--configs")) labels = value;
        else if (batch && !strcmp(key, "--output")) output = value;
        else ok = false;
        if (!ok) { fprintf(stderr, "Invalid option or value: %s %s\n", key, value); return 2; }
    }

    if (batch) {
        int sizes[MAX_SIZES];
        if ((!budget_set && n_sizes != 4) || (n_budgets != 1 && n_sizes != n_budgets) ||
            reps < 1 || !(cfg.mutation_prob > 0 && cfg.mutation_prob <= 0.5)) {
            fprintf(stderr, "Batch needs one budget or one per size, positive repetitions, and 0 < pm <= 0.5.\n");
            return 2;
        }
        for (size_t i = 0; i < n_sizes; ++i) {
            if (sizes_raw[i] > NQUEENS_MAX_BOARD_SIZE) {
                fprintf(stderr, "Invalid board size.\n");
                return 2;
            }
            sizes[i] = (int)sizes_raw[i];
            if (n_budgets == 1) budgets[i] = budgets[0];
        }
        GAConfig configs[4];
        size_t count = 0;
        bool seen[4] = {false};
        for (const char *p = labels; *p;) {
            if (*p < 'A' || *p > 'D' || seen[*p - 'A']) {
                fprintf(stderr, "Use a comma-separated subset of A,B,C,D.\n");
                return 2;
            }
            seen[*p - 'A'] = true;
            configs[count] = cfg;
            configs[count].selection_method = *p == 'B' ? SELECTION_RANK : SELECTION_TOURNAMENT;
            if (*p == 'C') configs[count].mutation_prob *= 0.5;
            if (*p == 'D') configs[count].mutation_prob *= 2.0;
            ++count;
            ++p;
            if (!*p) break;
            if (*p != ',' || !p[1]) { fprintf(stderr, "Invalid config list.\n"); return 2; }
            ++p;
        }
        if (!count) { fprintf(stderr, "Select at least one configuration.\n"); return 2; }
        BatchConfig b = {sizes, n_sizes, reps, cfg.seed, configs, count, budgets, include_random, output};
        printf("Running %zu experiments (configs %s, seed %" PRIu64 ")...\n",
               n_sizes * (size_t)reps * (count + (include_random ? 1U : 0U)), labels, cfg.seed);
        fflush(stdout);
        StatusCode st = batch_run_experiments(&b);
        if (st != STATUS_OK) { fprintf(stderr, "%s\n", status_code_to_string(st)); return 1; }
        printf("CSV written: %s (and companion progress CSV)\n", output);
        return 0;
    }

    char error[256];
    StatusCode st = config_validate(&cfg, error, sizeof(error));
    if (st != STATUS_OK && st != STATUS_ERR_NO_SOLUTION) {
        fprintf(stderr, "%s\n", error);
        return 2;
    }
    RunResult result = {0};
    ProgressLog log = {0};
    st = random ? random_search_run(&cfg, &result) : ga_run(&cfg, &result, &log);
    if (st == STATUS_OK) {
        run_result_print(stdout, &result);
        if (!random) {
            st = progress_log_export_csv(&log, log_path);
            if (st == STATUS_OK) printf("Progress log: %s\n", log_path);
        }
    }
    if (st != STATUS_OK) fprintf(stderr, "%s\n", status_code_to_string(st));
    run_result_free(&result);
    progress_log_free(&log);
    return st == STATUS_OK ? 0 : 1;
}
