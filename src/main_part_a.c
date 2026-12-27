#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fitness.h"
#include "ga_types.h"
#include "initialization.h"
#include "representation.h"
#include "rng.h"
#include "selection.h"
#include "validator.h"

#define INPUT_BUF_SIZE 1024

static int read_line(const char *prompt, char *buf, size_t buf_size) {
    size_t len;

    if (prompt != NULL) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (fgets(buf, (int)buf_size, stdin) == NULL) {
        return 0;
    }
    len = strlen(buf);
    if (len > 0U && buf[len - 1U] == '\n') {
        buf[len - 1U] = '\0';
    } else if (len == buf_size - 1U) {
        /* Drain excess characters from the line */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    return 1;
}

static int parse_int_strict(const char *str, int *out_val) {
    char *endptr = NULL;
    long val;

    if (str == NULL || out_val == NULL) {
        return 0;
    }
    while (isspace((unsigned char)*str)) {
        ++str;
    }
    if (*str == '\0') {
        return 0;
    }

    errno = 0;
    val = strtol(str, &endptr, 10);
    if (errno != 0 || endptr == str) {
        return 0;
    }
    while (isspace((unsigned char)*endptr)) {
        ++endptr;
    }
    if (*endptr != '\0') {
        return 0;
    }
    if (val < (long)INT32_MIN || val > (long)INT32_MAX) {
        return 0;
    }
    *out_val = (int)val;
    return 1;
}

static int parse_u64_strict(const char *str, uint64_t *out_val) {
    char *endptr = NULL;
    unsigned long long val;

    if (str == NULL || out_val == NULL) {
        return 0;
    }
    while (isspace((unsigned char)*str)) {
        ++str;
    }
    if (*str == '\0' || *str == '-') {
        return 0;
    }

    errno = 0;
    val = strtoull(str, &endptr, 10);
    if (errno != 0 || endptr == str) {
        return 0;
    }
    while (isspace((unsigned char)*endptr)) {
        ++endptr;
    }
    if (*endptr != '\0') {
        return 0;
    }
    *out_val = (uint64_t)val;
    return 1;
}

static int parse_double_strict(const char *str, double *out_val) {
    char *endptr = NULL;
    double val;

    if (str == NULL || out_val == NULL) {
        return 0;
    }
    while (isspace((unsigned char)*str)) {
        ++str;
    }
    if (*str == '\0') {
        return 0;
    }

    errno = 0;
    val = strtod(str, &endptr);
    if (errno != 0 || endptr == str) {
        return 0;
    }
    while (isspace((unsigned char)*endptr)) {
        ++endptr;
    }
    if (*endptr != '\0') {
        return 0;
    }
    *out_val = val;
    return 1;
}

static void print_menu(const GAConfig *cfg, int has_pop, int pop_size, int board_size) {
    printf("\n=========================================================\n");
    printf("  CS3005 Project 3 - N-Queens GA (Part A Demo Console)\n");
    printf("=========================================================\n");
    printf("Current config: N=%d, pop=%d, selection=%s (k=%d, s=%.2f), "
           "elite=%d, seed=%llu\n",
           cfg->board_size,
           cfg->population_size,
           selection_method_to_string(cfg->selection_method),
           cfg->tournament_size,
           cfg->rank_selection_pressure,
           cfg->elite_count,
           (unsigned long long)cfg->seed);
    if (has_pop) {
        printf("Active population: size=%d, N=%d\n", pop_size, board_size);
    } else {
        printf("Active population: (none)\n");
    }
    printf("---------------------------------------------------------\n");
    printf("  1. Configure parameters & validate\n");
    printf("  2. Initialize & evaluate population\n");
    printf("  3. Inspect individual by index\n");
    printf("  4. Run parent selection demo\n");
    printf("  5. Validate a custom chromosome\n");
    printf("  6. Verify seed reproducibility\n");
    printf("  0. Exit\n");
    printf("---------------------------------------------------------\n");
}

static int action_configure(GAConfig *cfg) {
    GAConfig candidate = *cfg;
    char buf[INPUT_BUF_SIZE];
    char err_buf[256];
    int iv;
    double dv;
    uint64_t uv;
    BoardCase bc;
    StatusCode st;

    if (!read_line("Board size N (1..256): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &iv)) {
        printf("Error: invalid integer for N.\n");
        return 1;
    }
    bc = board_classify_size(iv);
    printf("Board case: %s\n", board_case_description(bc));
    if (bc == BOARD_CASE_INVALID || bc == BOARD_CASE_NO_SOLUTION) {
        printf("Configuration unchanged.\n");
        return 1;
    }
    candidate.board_size = iv;

    if (!read_line("Population size (>= 2, odd sizes allowed): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &iv)) {
        printf("Error: invalid integer for population size.\n");
        return 1;
    }
    candidate.population_size = iv;

    if (!read_line("Selection method (0 = Tournament, 1 = Rank-based): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &iv)) {
        printf("Error: invalid integer for selection method.\n");
        return 1;
    }
    candidate.selection_method = (SelectionMethod)iv;

    if (candidate.selection_method == SELECTION_TOURNAMENT) {
        if (!read_line("Tournament size (2..population_size): ", buf, sizeof(buf))) {
            return 0;
        }
        if (!parse_int_strict(buf, &iv)) {
            printf("Error: invalid integer for tournament size.\n");
            return 1;
        }
        candidate.tournament_size = iv;
    } else if (candidate.selection_method == SELECTION_RANK) {
        if (!read_line("Rank selection pressure s (1.0..2.0): ", buf, sizeof(buf))) {
            return 0;
        }
        if (!parse_double_strict(buf, &dv)) {
            printf("Error: invalid number for selection pressure.\n");
            return 1;
        }
        candidate.rank_selection_pressure = dv;
    }

    if (!read_line("Elite count (0..population_size-1): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &iv)) {
        printf("Error: invalid integer for elite count.\n");
        return 1;
    }
    candidate.elite_count = iv;

    if (!read_line("Random seed (unsigned integer): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_u64_strict(buf, &uv)) {
        printf("Error: invalid unsigned integer for seed.\n");
        return 1;
    }
    candidate.seed = uv;

    st = config_validate(&candidate, err_buf, sizeof(err_buf));
    if (st != STATUS_OK) {
        printf("Validation FAILED (%s): %s\n", status_code_to_string(st), err_buf);
        printf("Configuration unchanged.\n");
        return 1;
    }

    *cfg = candidate;
    printf("Configuration updated and validated successfully.\n");
    return 1;
}

static void action_init_and_eval(const GAConfig *cfg, Population *pop, int *has_pop) {
    Population new_pop;
    Rng rng;
    long long eval_counter = 0LL;
    int eval_now = 0;
    int best_conflicts = 0;
    int worst_conflicts = 0;
    double avg_conflicts = 0.0;
    int best_idx;
    ValidationStatus vstatus;
    StatusCode st;

    st = population_init(&new_pop, cfg->population_size, cfg->board_size);
    if (st != STATUS_OK) {
        printf("Error initializing population: %s\n", status_code_to_string(st));
        return;
    }

    rng_seed(&rng, cfg->seed);
    st = init_population(&new_pop, &rng);
    if (st != STATUS_OK) {
        printf("Error shuffling population: %s\n", status_code_to_string(st));
        population_free(&new_pop);
        return;
    }

    st = fitness_evaluate_population(&new_pop, &eval_counter, cfg->max_evaluations, &eval_now);
    if (st != STATUS_OK) {
        printf("Error evaluating population: %s\n", status_code_to_string(st));
        population_free(&new_pop);
        return;
    }

    population_free(pop);
    *pop = new_pop;
    *has_pop = 1;

    st = fitness_population_stats(pop, &best_conflicts, &avg_conflicts, &worst_conflicts);
    if (st == STATUS_OK) {
        printf("Population initialized & evaluated (%d evaluations).\n", eval_now);
        printf("Stats -> best: %d, avg: %.2f, worst: %d\n",
               best_conflicts, avg_conflicts, worst_conflicts);
    }

    best_idx = fitness_find_best_index(pop);
    if (best_idx >= 0) {
        vstatus = validate_individual_solution(&pop->individuals[best_idx]);
        printf("Best individual index: %d (conflicts=%d)\n",
               best_idx, pop->individuals[best_idx].conflicts);
        printf("Independent validator: %s\n", validation_status_to_string(vstatus));
        board_print(stdout, pop->individuals[best_idx].genes, pop->board_size);
    }
}

static int action_inspect_individual(const Population *pop, int has_pop) {
    char buf[INPUT_BUF_SIZE];
    int idx;
    ValidationStatus vstatus;

    if (!has_pop) {
        printf("Initialize a population first (menu option 2).\n");
        return 1;
    }

    printf("Individual index (0..%d): ", pop->size - 1);
    fflush(stdout);
    if (!read_line(NULL, buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &idx) || idx < 0 || idx >= pop->size) {
        printf("Error: index must be in [0, %d].\n", pop->size - 1);
        return 1;
    }

    vstatus = validate_individual_solution(&pop->individuals[idx]);
    printf("Individual #%d: evaluated=%s, conflicts=%d\n",
           idx,
           pop->individuals[idx].is_evaluated ? "true" : "false",
           pop->individuals[idx].conflicts);
    printf("Independent validator: %s\n", validation_status_to_string(vstatus));
    board_print(stdout, pop->individuals[idx].genes, pop->board_size);
    return 1;
}

static int action_selection_demo(const GAConfig *cfg, const Population *pop, int has_pop) {
    char buf[INPUT_BUF_SIZE];
    int draws;
    int i;
    int *counts;
    int best_idx;
    int worst_idx;
    Rng rng;
    RankSelectionTable rtable;

    if (!has_pop) {
        printf("Initialize a population first (menu option 2).\n");
        return 1;
    }

    if (!read_line("Number of parent selections to draw (1..100000): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &draws) || draws < 1 || draws > 100000) {
        printf("Error: draws must be in [1, 100000].\n");
        return 1;
    }

    counts = (int *)calloc((size_t)pop->size, sizeof(int));
    if (counts == NULL) {
        printf("Error: memory allocation failed.\n");
        return 1;
    }

    rng_seed(&rng, cfg->seed ^ 0xA5A5A5A5A5A5A5A5ULL);
    if (cfg->selection_method == SELECTION_RANK) {
        if (rank_table_build(&rtable, pop, cfg->rank_selection_pressure) != STATUS_OK) {
            printf("Error building rank selection table.\n");
            free(counts);
            return 1;
        }
        for (i = 0; i < draws; ++i) {
            int chosen = rank_table_select(&rtable, &rng);
            if (chosen >= 0) {
                ++counts[chosen];
            }
        }
        rank_table_free(&rtable);
    } else {
        for (i = 0; i < draws; ++i) {
            int chosen = selection_tournament(pop, cfg->tournament_size, &rng);
            if (chosen >= 0) {
                ++counts[chosen];
            }
        }
    }

    best_idx = 0;
    worst_idx = 0;
    for (i = 1; i < pop->size; ++i) {
        if (pop->individuals[i].conflicts < pop->individuals[best_idx].conflicts) {
            best_idx = i;
        }
        if (pop->individuals[i].conflicts > pop->individuals[worst_idx].conflicts) {
            worst_idx = i;
        }
    }

    printf("Method: %s (%d draws)\n",
           selection_method_to_string(cfg->selection_method), draws);
    printf("Best individual  (#%d, conflicts=%d): selected %d times (%.2f%%)\n",
           best_idx,
           pop->individuals[best_idx].conflicts,
           counts[best_idx],
           100.0 * (double)counts[best_idx] / (double)draws);
    printf("Worst individual (#%d, conflicts=%d): selected %d times (%.2f%%)\n",
           worst_idx,
           pop->individuals[worst_idx].conflicts,
           counts[worst_idx],
           100.0 * (double)counts[worst_idx] / (double)draws);

    free(counts);
    return 1;
}

static int action_validate_custom(void) {
    char buf[INPUT_BUF_SIZE];
    int n;
    int *genes;
    int count = 0;
    char *cursor;
    ValidationStatus perm_status;
    ValidationStatus sol_status;

    if (!read_line("Board size N for custom chromosome (1..256): ", buf, sizeof(buf))) {
        return 0;
    }
    if (!parse_int_strict(buf, &n) || n < NQUEENS_MIN_BOARD_SIZE || n > NQUEENS_MAX_BOARD_SIZE) {
        printf("Error: N must be in [%d, %d].\n",
               NQUEENS_MIN_BOARD_SIZE, NQUEENS_MAX_BOARD_SIZE);
        return 1;
    }

    genes = (int *)calloc((size_t)n, sizeof(int));
    if (genes == NULL) {
        printf("Error: memory allocation failed.\n");
        return 1;
    }

    printf("Enter %d row integers separated by spaces (e.g. 1 3 0 2): ", n);
    fflush(stdout);
    if (!read_line(NULL, buf, sizeof(buf))) {
        free(genes);
        return 0;
    }

    cursor = buf;
    while (count < n) {
        char *endptr = NULL;
        long val;
        while (isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }
        errno = 0;
        val = strtol(cursor, &endptr, 10);
        if (errno != 0 || endptr == cursor || val < (long)INT32_MIN || val > (long)INT32_MAX) {
            printf("Error: malformed integer token near '%s'.\n", cursor);
            free(genes);
            return 1;
        }
        genes[count++] = (int)val;
        cursor = endptr;
    }

    while (isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    if (count != n || *cursor != '\0') {
        printf("Error: expected exactly %d integers, got %d.\n", n, count);
        free(genes);
        return 1;
    }

    perm_status = validate_permutation(genes, n);
    sol_status = validate_solution(genes, n);
    printf("Permutation check    : %s\n",
           (perm_status == VALID_OK)
               ? "VALID permutation (in range, no duplicates)"
               : validation_status_to_string(perm_status));
    if (perm_status == VALID_OK) {
        printf("Diagonal conflict cnt: %d\n", fitness_count_conflicts(genes, n));
    }
    printf("Full solution check  : %s\n", validation_status_to_string(sol_status));
    if (perm_status == VALID_OK) {
        board_print(stdout, genes, n);
    }

    free(genes);
    return 1;
}

static void action_verify_reproducibility(const GAConfig *cfg) {
    Population p1;
    Population p2;
    Rng rng1;
    Rng rng2;
    int i;
    int c;
    int identical = 1;

    if (population_init(&p1, cfg->population_size, cfg->board_size) != STATUS_OK) {
        printf("Error: allocation failed.\n");
        return;
    }
    if (population_init(&p2, cfg->population_size, cfg->board_size) != STATUS_OK) {
        population_free(&p1);
        printf("Error: allocation failed.\n");
        return;
    }

    rng_seed(&rng1, cfg->seed);
    rng_seed(&rng2, cfg->seed);
    (void)init_population(&p1, &rng1);
    (void)init_population(&p2, &rng2);
    (void)fitness_evaluate_population(&p1, NULL, 0LL, NULL);
    (void)fitness_evaluate_population(&p2, NULL, 0LL, NULL);

    for (i = 0; i < p1.size && identical; ++i) {
        if (p1.individuals[i].conflicts != p2.individuals[i].conflicts) {
            identical = 0;
            break;
        }
        for (c = 0; c < p1.board_size; ++c) {
            if (p1.individuals[i].genes[c] != p2.individuals[i].genes[c]) {
                identical = 0;
                break;
            }
        }
    }

    printf("Reproducibility check (N=%d, pop=%d, seed=%llu): %s\n",
           cfg->board_size,
           cfg->population_size,
           (unsigned long long)cfg->seed,
           identical ? "IDENTICAL (PASS)" : "MISMATCH (FAIL)");

    population_free(&p1);
    population_free(&p2);
}

int main(void) {
    GAConfig cfg = config_create_default(8);
    Population pop;
    int has_pop = 0;
    char buf[INPUT_BUF_SIZE];
    int choice;

    pop.individuals = NULL;
    pop.size = 0;
    pop.board_size = 0;

    for (;;) {
        print_menu(&cfg, has_pop, pop.size, pop.board_size);
        if (!read_line("Select option: ", buf, sizeof(buf))) {
            printf("\nEOF reached. Exiting.\n");
            break;
        }
        if (!parse_int_strict(buf, &choice)) {
            printf("Invalid input. Please enter a menu number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                if (!action_configure(&cfg)) {
                    goto cleanup;
                }
                break;
            case 2:
                action_init_and_eval(&cfg, &pop, &has_pop);
                break;
            case 3:
                if (!action_inspect_individual(&pop, has_pop)) {
                    goto cleanup;
                }
                break;
            case 4:
                if (!action_selection_demo(&cfg, &pop, has_pop)) {
                    goto cleanup;
                }
                break;
            case 5:
                if (!action_validate_custom()) {
                    goto cleanup;
                }
                break;
            case 6:
                action_verify_reproducibility(&cfg);
                break;
            case 0:
                printf("Exiting cleanly.\n");
                goto cleanup;
            default:
                printf("Unknown option %d. Choose 0..6.\n", choice);
                break;
        }
    }

cleanup:
    population_free(&pop);
    return 0;
}
