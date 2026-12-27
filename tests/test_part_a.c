#include <math.h>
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

typedef int (*TestFn)(char *detail, size_t detail_size);

typedef struct {
    const char *id;
    const char *name;
    TestFn fn;
} TestCase;

static int fail_msg(char *detail, size_t detail_size, const char *msg) {
    (void)snprintf(detail, detail_size, "%s", msg);
    return 0;
}

/* TC-01: Known valid 4-Queens [1, 3, 0, 2] */
static int test_tc01_valid_n4(char *detail, size_t detail_size) {
    static const int genes[4] = {1, 3, 0, 2};
    int conflicts = fitness_count_conflicts(genes, 4);
    ValidationStatus vs = validate_solution(genes, 4);

    if (conflicts != 0) {
        (void)snprintf(detail, detail_size, "expected 0 conflicts, got %d", conflicts);
        return 0;
    }
    if (vs != VALID_OK) {
        (void)snprintf(detail, detail_size, "expected VALID_OK, got %s",
                       validation_status_to_string(vs));
        return 0;
    }
    (void)snprintf(detail, detail_size, "conflicts=0, validator=VALID_OK");
    return 1;
}

/* TC-02: Known valid 8-Queens [0, 4, 7, 5, 2, 6, 1, 3] */
static int test_tc02_valid_n8(char *detail, size_t detail_size) {
    static const int genes[8] = {0, 4, 7, 5, 2, 6, 1, 3};
    int conflicts = fitness_count_conflicts(genes, 8);
    ValidationStatus vs = validate_solution(genes, 8);

    if (conflicts != 0 || vs != VALID_OK) {
        (void)snprintf(detail, detail_size, "conflicts=%d, status=%s",
                       conflicts, validation_status_to_string(vs));
        return 0;
    }
    (void)snprintf(detail, detail_size, "conflicts=0, validator=VALID_OK");
    return 1;
}

/* TC-03: Trivial case N = 1 */
static int test_tc03_trivial_n1(char *detail, size_t detail_size) {
    static const int genes[1] = {0};
    GAConfig cfg = config_create_default(1);
    char err_buf[128];

    if (board_classify_size(1) != BOARD_CASE_TRIVIAL) {
        return fail_msg(detail, detail_size, "N=1 not classified as BOARD_CASE_TRIVIAL");
    }
    if (fitness_count_conflicts(genes, 1) != 0) {
        return fail_msg(detail, detail_size, "N=1 conflicts != 0");
    }
    if (validate_solution(genes, 1) != VALID_OK) {
        return fail_msg(detail, detail_size, "N=1 failed solution validation");
    }
    if (config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
        (void)snprintf(detail, detail_size, "N=1 config rejected: %s", err_buf);
        return 0;
    }
    (void)snprintf(detail, detail_size, "classified=TRIVIAL, conflicts=0, VALID_OK");
    return 1;
}

/* TC-04: Known hand-calculated diagonal conflicts */
static int test_tc04_known_conflicts(char *detail, size_t detail_size) {
    static const int g6[4] = {0, 1, 2, 3}; /* C(4,2) = 6 */
    static const int g2[4] = {0, 1, 3, 2}; /* (0,1) and (2,3) -> 2 */
    static const int g1[4] = {1, 3, 2, 0}; /* (1,2) -> 1 */

    int c6 = fitness_count_conflicts(g6, 4);
    int c2 = fitness_count_conflicts(g2, 4);
    int c1 = fitness_count_conflicts(g1, 4);

    if (c6 != 6 || c2 != 2 || c1 != 1) {
        (void)snprintf(detail, detail_size, "got c6=%d, c2=%d, c1=%d", c6, c2, c1);
        return 0;
    }
    if (validate_solution(g6, 4) != VALID_ERR_DIAGONAL_CONFLICT ||
        validate_solution(g2, 4) != VALID_ERR_DIAGONAL_CONFLICT ||
        validate_solution(g1, 4) != VALID_ERR_DIAGONAL_CONFLICT) {
        return fail_msg(detail, detail_size, "validator failed to report DIAGONAL_CONFLICT");
    }
    (void)snprintf(detail, detail_size, "c([0,1,2,3])=6, c([0,1,3,2])=2, c([1,3,2,0])=1");
    return 1;
}

/* TC-05: Duplicate row values */
static int test_tc05_duplicate_rows(char *detail, size_t detail_size) {
    static const int dup_genes[4] = {1, 1, 0, 2};
    ValidationStatus vp = validate_permutation(dup_genes, 4);
    ValidationStatus vs = validate_solution(dup_genes, 4);

    if (vp != VALID_ERR_DUPLICATE_ROW || vs != VALID_ERR_DUPLICATE_ROW) {
        (void)snprintf(detail, detail_size, "got perm=%d, sol=%d", (int)vp, (int)vs);
        return 0;
    }
    (void)snprintf(detail, detail_size, "detected VALID_ERR_DUPLICATE_ROW");
    return 1;
}

/* TC-06: Out-of-range row values */
static int test_tc06_out_of_range(char *detail, size_t detail_size) {
    static const int high_genes[4] = {1, 4, 0, 2};
    static const int neg_genes[4] = {-1, 3, 0, 2};

    if (validate_solution(high_genes, 4) != VALID_ERR_OUT_OF_RANGE) {
        return fail_msg(detail, detail_size, "row=4 not rejected as OUT_OF_RANGE");
    }
    if (validate_solution(neg_genes, 4) != VALID_ERR_OUT_OF_RANGE) {
        return fail_msg(detail, detail_size, "row=-1 not rejected as OUT_OF_RANGE");
    }
    (void)snprintf(detail, detail_size, "row=4 and row=-1 rejected as OUT_OF_RANGE");
    return 1;
}

/* TC-07: Validator independence from stored Individual.conflicts */
static int test_tc07_validator_independence(char *detail, size_t detail_size) {
    Individual ind;
    static const int bad[4] = {0, 1, 2, 3};
    static const int good[4] = {1, 3, 0, 2};

    if (individual_init(&ind, 4) != STATUS_OK) {
        return fail_msg(detail, detail_size, "individual_init failed");
    }

    /* Forge conflicts = 0 on an invalid board */
    memcpy(ind.genes, bad, sizeof(bad));
    ind.conflicts = 0;
    ind.is_evaluated = true;
    if (validate_individual_solution(&ind) != VALID_ERR_DIAGONAL_CONFLICT) {
        individual_free(&ind);
        return fail_msg(detail, detail_size, "validator trusted forged conflicts=0");
    }

    /* Forge conflicts = 99 on a valid board */
    memcpy(ind.genes, good, sizeof(good));
    ind.conflicts = 99;
    ind.is_evaluated = false;
    if (validate_individual_solution(&ind) != VALID_OK) {
        individual_free(&ind);
        return fail_msg(detail, detail_size, "validator rejected valid board due to forged conflicts=99");
    }

    individual_free(&ind);
    (void)snprintf(detail, detail_size, "ignored forged conflicts=0 and conflicts=99");
    return 1;
}

/* TC-08: Special board sizes classification & config validation */
static int test_tc08_special_board_sizes(char *detail, size_t detail_size) {
    int invalid_sizes[] = {0, -5, 257};
    int no_sol_sizes[] = {2, 3};
    int valid_sizes[] = {4, 8, 16, 32, 64};
    char err_buf[128];
    size_t i;

    for (i = 0U; i < sizeof(invalid_sizes) / sizeof(invalid_sizes[0]); ++i) {
        GAConfig cfg = config_create_default(invalid_sizes[i]);
        if (board_classify_size(invalid_sizes[i]) != BOARD_CASE_INVALID ||
            config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_ERR_INVALID_BOARD_SIZE) {
            return fail_msg(detail, detail_size, "invalid board size was not rejected");
        }
    }
    for (i = 0U; i < sizeof(no_sol_sizes) / sizeof(no_sol_sizes[0]); ++i) {
        GAConfig cfg = config_create_default(no_sol_sizes[i]);
        if (board_classify_size(no_sol_sizes[i]) != BOARD_CASE_NO_SOLUTION ||
            config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_ERR_NO_SOLUTION) {
            return fail_msg(detail, detail_size, "N=2 or N=3 not rejected as NO_SOLUTION");
        }
    }
    for (i = 0U; i < sizeof(valid_sizes) / sizeof(valid_sizes[0]); ++i) {
        GAConfig cfg = config_create_default(valid_sizes[i]);
        if (board_classify_size(valid_sizes[i]) != BOARD_CASE_SOLVABLE ||
            config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
            return fail_msg(detail, detail_size, "valid board size rejected");
        }
    }

    (void)snprintf(detail, detail_size, "0,-5,257=INVALID; 2,3=NO_SOLUTION; 4,8,16,32,64=OK");
    return 1;
}

/* TC-09: Invalid GA parameters rejected */
static int test_tc09_invalid_params(char *detail, size_t detail_size) {
    char err_buf[128];
    GAConfig base = config_create_default(8);
    GAConfig bad;
    int rejected = 0;

    bad = base; bad.population_size = 1;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.elite_count = -1;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.elite_count = bad.population_size;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.crossover_prob = -0.1;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.crossover_prob = 1.05;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.mutation_prob = -0.01;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.mutation_prob = 1.2;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.tournament_size = 1;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.tournament_size = bad.population_size + 1;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.selection_method = SELECTION_RANK; bad.rank_selection_pressure = 0.9;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.selection_method = SELECTION_RANK; bad.rank_selection_pressure = 2.1;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.max_generations = 0;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.max_evaluations = 0;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    bad = base; bad.crossover_prob = NAN;
    rejected += (config_validate(&bad, err_buf, sizeof(err_buf)) != STATUS_OK);

    if (rejected != 14) {
        (void)snprintf(detail, detail_size, "only %d/14 invalid configs rejected", rejected);
        return 0;
    }
    (void)snprintf(detail, detail_size, "14/14 invalid configs rejected");
    return 1;
}

/* TC-10: Boundary valid parameters (including pc=0, pm=0) */
static int test_tc10_boundary_valid_params(char *detail, size_t detail_size) {
    char err_buf[128];
    GAConfig cfg = config_create_default(8);

    cfg.population_size = 10;
    cfg.crossover_prob = 0.0;
    cfg.mutation_prob = 0.0;
    cfg.elite_count = 0;
    cfg.tournament_size = 2;
    if (config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
        (void)snprintf(detail, detail_size, "lower boundary rejected: %s", err_buf);
        return 0;
    }

    cfg.crossover_prob = 1.0;
    cfg.mutation_prob = 1.0;
    cfg.elite_count = cfg.population_size - 1;
    cfg.tournament_size = cfg.population_size;
    if (config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
        (void)snprintf(detail, detail_size, "upper boundary rejected: %s", err_buf);
        return 0;
    }

    cfg.selection_method = SELECTION_RANK;
    cfg.rank_selection_pressure = 1.0;
    if (config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
        (void)snprintf(detail, detail_size, "rank pressure 1.0 rejected: %s", err_buf);
        return 0;
    }
    cfg.rank_selection_pressure = 2.0;
    if (config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
        (void)snprintf(detail, detail_size, "rank pressure 2.0 rejected: %s", err_buf);
        return 0;
    }

    (void)snprintf(detail, detail_size, "pc=0/1, pm=0/1, elite=0/P-1, k=2/P, s=1/2 accepted");
    return 1;
}

/* TC-11: Odd population sizes (3, 5, 11, 51) */
static int test_tc11_odd_population_sizes(char *detail, size_t detail_size) {
    static const int sizes[4] = {3, 5, 11, 51};
    size_t s;
    Rng rng;

    rng_seed(&rng, 12345ULL);
    for (s = 0U; s < 4U; ++s) {
        Population pop;
        GAConfig cfg = config_create_default(8);
        char err_buf[128];
        int best = 0;
        int worst = 0;
        double avg = 0.0;
        int idx_t;
        int idx_r;

        cfg.population_size = sizes[s];
        cfg.tournament_size = 2;
        if (config_validate(&cfg, err_buf, sizeof(err_buf)) != STATUS_OK) {
            return fail_msg(detail, detail_size, "odd population config rejected");
        }
        if (population_init(&pop, sizes[s], 8) != STATUS_OK ||
            init_population(&pop, &rng) != STATUS_OK ||
            fitness_evaluate_population(&pop, NULL, 0LL, NULL) != STATUS_OK ||
            fitness_population_stats(&pop, &best, &avg, &worst) != STATUS_OK) {
            population_free(&pop);
            return fail_msg(detail, detail_size, "odd population lifecycle/eval failed");
        }

        idx_t = selection_tournament(&pop, 2, &rng);
        idx_r = selection_rank_based(&pop, 1.5, &rng);
        population_free(&pop);

        if (idx_t < 0 || idx_t >= sizes[s] || idx_r < 0 || idx_r >= sizes[s]) {
            return fail_msg(detail, detail_size, "selection returned out-of-range index");
        }
    }

    (void)snprintf(detail, detail_size, "sizes 3, 5, 11, 51 passed init/eval/stats/selection");
    return 1;
}

/* TC-12: Repeated invariant check for initialization (4,000 permutations) */
static int test_tc12_init_permutations_stress(char *detail, size_t detail_size) {
    static const int sizes[4] = {4, 8, 16, 32};
    const int trials_per_size = 1000;
    int total = 0;
    size_t s;
    Rng rng;

    rng_seed(&rng, 2026ULL);
    for (s = 0U; s < 4U; ++s) {
        Individual ind;
        int t;

        if (individual_init(&ind, sizes[s]) != STATUS_OK) {
            return fail_msg(detail, detail_size, "individual_init failed");
        }
        for (t = 0; t < trials_per_size; ++t) {
            if (init_individual_permutation(&ind, &rng) != STATUS_OK) {
                individual_free(&ind);
                return fail_msg(detail, detail_size, "init_individual_permutation failed");
            }
            if (validate_permutation(ind.genes, sizes[s]) != VALID_OK) {
                individual_free(&ind);
                return fail_msg(detail, detail_size, "generated invalid permutation");
            }
            if (ind.is_evaluated || ind.conflicts != -1) {
                individual_free(&ind);
                return fail_msg(detail, detail_size, "init did not reset evaluation metadata");
            }
            ++total;
        }
        individual_free(&ind);
    }

    (void)snprintf(detail, detail_size, "%d/%d permutations valid (N=4,8,16,32)", total, total);
    return 1;
}

/* TC-13: Deep copy memory isolation and self-copy safety */
static int test_tc13_deep_copy_isolation(char *detail, size_t detail_size) {
    Population p1;
    Population p2;
    Rng rng;
    int orig_gene;

    rng_seed(&rng, 777ULL);
    p2.individuals = NULL;
    p2.size = 0;
    p2.board_size = 0;

    if (population_init(&p1, 5, 8) != STATUS_OK ||
        init_population(&p1, &rng) != STATUS_OK ||
        fitness_evaluate_population(&p1, NULL, 0LL, NULL) != STATUS_OK) {
        population_free(&p1);
        return fail_msg(detail, detail_size, "population setup failed");
    }

    if (population_copy(&p2, &p1) != STATUS_OK) {
        population_free(&p1);
        return fail_msg(detail, detail_size, "population_copy failed");
    }
    if (p1.individuals[0].genes == p2.individuals[0].genes) {
        population_free(&p1);
        population_free(&p2);
        return fail_msg(detail, detail_size, "copied individuals share genes pointer");
    }

    orig_gene = p1.individuals[0].genes[0];
    p2.individuals[0].genes[0] = (orig_gene + 1) % 8;
    p2.individuals[0].conflicts = 999;

    if (p1.individuals[0].genes[0] != orig_gene || p1.individuals[0].conflicts == 999) {
        population_free(&p1);
        population_free(&p2);
        return fail_msg(detail, detail_size, "mutating copy corrupted source");
    }

    /* Self-copy must succeed without corruption */
    if (individual_copy(&p1.individuals[0], &p1.individuals[0]) != STATUS_OK ||
        population_copy(&p1, &p1) != STATUS_OK) {
        population_free(&p1);
        population_free(&p2);
        return fail_msg(detail, detail_size, "self-copy failed");
    }

    population_free(&p1);
    population_free(&p2);
    (void)snprintf(detail, detail_size, "distinct heap buffers, mutation isolated, self-copy safe");
    return 1;
}

/* TC-14: Evaluation budget enforcement */
static int test_tc14_eval_budget_limit(char *detail, size_t detail_size) {
    Population pop;
    Rng rng;
    long long eval_counter = 0LL;
    int eval_now = 0;
    int i;
    int evaluated_flags = 0;

    rng_seed(&rng, 99ULL);
    if (population_init(&pop, 20, 8) != STATUS_OK ||
        init_population(&pop, &rng) != STATUS_OK) {
        population_free(&pop);
        return fail_msg(detail, detail_size, "population setup failed");
    }

    if (fitness_evaluate_population(&pop, &eval_counter, 7LL, &eval_now) != STATUS_OK) {
        population_free(&pop);
        return fail_msg(detail, detail_size, "fitness_evaluate_population failed");
    }
    for (i = 0; i < pop.size; ++i) {
        if (pop.individuals[i].is_evaluated) {
            ++evaluated_flags;
        }
    }
    population_free(&pop);

    if (eval_counter != 7LL || eval_now != 7 || evaluated_flags != 7) {
        (void)snprintf(detail, detail_size, "counter=%lld, now=%d, flags=%d",
                       eval_counter, eval_now, evaluated_flags);
        return 0;
    }
    (void)snprintf(detail, detail_size, "stopped strictly at budget=7 (20 individuals)");
    return 1;
}

/* TC-15: Reproducibility with fixed seed (including seed=0) */
static int test_tc15_seed_reproducibility(char *detail, size_t detail_size) {
    Population p1, p2, p3;
    Rng r1, r2, r3;
    int i, c;
    int same_seed_equal = 1;
    int diff_seed_equal = 1;

    if (population_init(&p1, 12, 8) != STATUS_OK ||
        population_init(&p2, 12, 8) != STATUS_OK ||
        population_init(&p3, 12, 8) != STATUS_OK) {
        population_free(&p1);
        population_free(&p2);
        population_free(&p3);
        return fail_msg(detail, detail_size, "population_init failed");
    }

    rng_seed(&r1, 0ULL);
    rng_seed(&r2, 0ULL);
    rng_seed(&r3, 1ULL);
    (void)init_population(&p1, &r1);
    (void)init_population(&p2, &r2);
    (void)init_population(&p3, &r3);

    for (i = 0; i < p1.size; ++i) {
        for (c = 0; c < p1.board_size; ++c) {
            if (p1.individuals[i].genes[c] != p2.individuals[i].genes[c]) {
                same_seed_equal = 0;
            }
            if (p1.individuals[i].genes[c] != p3.individuals[i].genes[c]) {
                diff_seed_equal = 0;
            }
        }
    }

    (void)fitness_evaluate_population(&p1, NULL, 0LL, NULL);
    (void)fitness_evaluate_population(&p2, NULL, 0LL, NULL);
    for (i = 0; i < 30; ++i) {
        if (selection_tournament(&p1, 3, &r1) != selection_tournament(&p2, 3, &r2)) {
            same_seed_equal = 0;
        }
    }

    population_free(&p1);
    population_free(&p2);
    population_free(&p3);

    if (!same_seed_equal) {
        return fail_msg(detail, detail_size, "same seed=0 produced divergent results");
    }
    if (diff_seed_equal) {
        return fail_msg(detail, detail_size, "seed=0 and seed=1 produced identical populations");
    }
    (void)snprintf(detail, detail_size, "seed=0 reproducible, seed=1 distinct");
    return 1;
}

/* TC-16: Tournament selection favors lower conflicts, retains weaker chances */
static int test_tc16_tournament_selection_stats(char *detail, size_t detail_size) {
    Population pop;
    Rng rng;
    int counts[5] = {0, 0, 0, 0, 0};
    static const int conflicts[5] = {0, 2, 5, 10, 20};
    const int draws = 20000;
    int i;

    if (population_init(&pop, 5, 4) != STATUS_OK) {
        return fail_msg(detail, detail_size, "population_init failed");
    }
    for (i = 0; i < 5; ++i) {
        pop.individuals[i].conflicts = conflicts[i];
        pop.individuals[i].is_evaluated = true;
    }

    rng_seed(&rng, 424242ULL);
    for (i = 0; i < draws; ++i) {
        int idx = selection_tournament(&pop, 3, &rng);
        if (idx < 0 || idx >= 5) {
            population_free(&pop);
            return fail_msg(detail, detail_size, "invalid index from selection_tournament");
        }
        ++counts[idx];
    }
    population_free(&pop);

    if (!(counts[0] > counts[1] && counts[1] > counts[2] &&
          counts[2] > counts[3] && counts[3] > counts[4] && counts[4] > 0)) {
        (void)snprintf(detail, detail_size, "unexpected ordering: [%d,%d,%d,%d,%d]",
                       counts[0], counts[1], counts[2], counts[3], counts[4]);
        return 0;
    }
    (void)snprintf(detail, detail_size, "best=%.1f%% > worst=%.2f%% (strictly ordered)",
                   100.0 * counts[0] / draws, 100.0 * counts[4] / draws);
    return 1;
}

/* TC-17: Rank-based selection matches theoretical probabilities & handles ties */
static int test_tc17_rank_selection_stats(char *detail, size_t detail_size) {
    Population pop;
    RankSelectionTable table;
    Rng rng;
    int counts[5] = {0, 0, 0, 0, 0};
    static const int conflicts[5] = {0, 2, 5, 10, 20};
    /* Theoretical linear ranking for P=5, s=1.5: idx 0 is best (0.30), idx 4 is worst (0.10) */
    static const double expected[5] = {0.30, 0.25, 0.20, 0.15, 0.10};
    const int draws = 50000;
    int i;
    double max_err = 0.0;

    if (population_init(&pop, 5, 4) != STATUS_OK) {
        return fail_msg(detail, detail_size, "population_init failed");
    }
    for (i = 0; i < 5; ++i) {
        pop.individuals[i].conflicts = conflicts[i];
        pop.individuals[i].is_evaluated = true;
    }

    if (rank_table_build(&table, &pop, 1.5) != STATUS_OK) {
        population_free(&pop);
        return fail_msg(detail, detail_size, "rank_table_build failed");
    }
    rng_seed(&rng, 987654ULL);
    for (i = 0; i < draws; ++i) {
        int idx = rank_table_select(&table, &rng);
        if (idx < 0 || idx >= 5) {
            rank_table_free(&table);
            population_free(&pop);
            return fail_msg(detail, detail_size, "invalid index from rank_table_select");
        }
        ++counts[idx];
    }
    rank_table_free(&table);

    for (i = 0; i < 5; ++i) {
        double obs = (double)counts[i] / (double)draws;
        double err = fabs(obs - expected[i]);
        if (err > max_err) {
            max_err = err;
        }
    }

    /* Also verify all-equal conflicts do not divide by zero or fail */
    for (i = 0; i < 5; ++i) {
        pop.individuals[i].conflicts = 4;
    }
    if (selection_rank_based(&pop, 1.5, &rng) < 0) {
        population_free(&pop);
        return fail_msg(detail, detail_size, "rank selection failed on all-equal conflicts");
    }
    population_free(&pop);

    if (max_err > 0.02) {
        (void)snprintf(detail, detail_size, "max prob error %.4f exceeds 0.02", max_err);
        return 0;
    }
    (void)snprintf(detail, detail_size, "max_err=%.4f vs [0.30,0.25,0.20,0.15,0.10], ties safe",
                   max_err);
    return 1;
}

/* TC-18: Defensive NULL-pointer handling */
static int test_tc18_null_safety(char *detail, size_t detail_size) {
    char err_buf[64];
    int ok = 1;

    rng_seed(NULL, 1ULL);
    individual_free(NULL);
    population_free(NULL);
    run_result_free(NULL);
    rank_table_free(NULL);

    ok &= (individual_init(NULL, 4) == STATUS_ERR_NULL_PTR);
    ok &= (individual_copy(NULL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (population_init(NULL, 4, 4) == STATUS_ERR_NULL_PTR);
    ok &= (population_copy(NULL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (config_validate(NULL, err_buf, sizeof(err_buf)) == STATUS_ERR_NULL_PTR);
    ok &= (init_individual_permutation(NULL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (init_population(NULL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (fitness_count_conflicts(NULL, 4) == -1);
    ok &= (fitness_evaluate_individual(NULL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (fitness_evaluate_population(NULL, NULL, 0LL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (fitness_find_best_index(NULL) == -1);
    ok &= (fitness_population_stats(NULL, NULL, NULL, NULL) == STATUS_ERR_NULL_PTR);
    ok &= (selection_tournament(NULL, 2, NULL) == -1);
    ok &= (rank_table_build(NULL, NULL, 1.5) == STATUS_ERR_NULL_PTR);
    ok &= (rank_table_select(NULL, NULL) == -1);
    ok &= (selection_rank_based(NULL, 1.5, NULL) == -1);
    ok &= (selection_select_parent(NULL, NULL, NULL) == -1);
    ok &= (validate_permutation(NULL, 4) == VALID_ERR_NULL_INPUT);
    ok &= (validate_solution(NULL, 4) == VALID_ERR_NULL_INPUT);
    ok &= (validate_individual_solution(NULL) == VALID_ERR_NULL_INPUT);

    if (!ok) {
        return fail_msg(detail, detail_size, "one or more APIs mishandled NULL pointer");
    }
    (void)snprintf(detail, detail_size, "all public APIs safely handled NULL inputs");
    return 1;
}

int main(void) {
    static const TestCase tests[] = {
        {"TC-01", "Known valid 4-Queens [1,3,0,2]", test_tc01_valid_n4},
        {"TC-02", "Known valid 8-Queens solution", test_tc02_valid_n8},
        {"TC-03", "Trivial board size N = 1", test_tc03_trivial_n1},
        {"TC-04", "Hand-calculated diagonal conflicts", test_tc04_known_conflicts},
        {"TC-05", "Duplicate row value detection", test_tc05_duplicate_rows},
        {"TC-06", "Out-of-range row value detection", test_tc06_out_of_range},
        {"TC-07", "Validator ignores stored conflicts", test_tc07_validator_independence},
        {"TC-08", "Special board sizes (0,-5,2,3,257,4..64)", test_tc08_special_board_sizes},
        {"TC-09", "Invalid GA parameters rejected", test_tc09_invalid_params},
        {"TC-10", "Boundary valid parameters (pc=0, pm=0, ...)", test_tc10_boundary_valid_params},
        {"TC-11", "Odd population sizes (3,5,11,51)", test_tc11_odd_population_sizes},
        {"TC-12", "Init permutation invariant (4,000 checks)", test_tc12_init_permutations_stress},
        {"TC-13", "Deep copy memory isolation & self-copy", test_tc13_deep_copy_isolation},
        {"TC-14", "Evaluation budget enforcement", test_tc14_eval_budget_limit},
        {"TC-15", "Fixed-seed reproducibility (seed=0/1)", test_tc15_seed_reproducibility},
        {"TC-16", "Tournament selection statistics", test_tc16_tournament_selection_stats},
        {"TC-17", "Rank-based selection probabilities & ties", test_tc17_rank_selection_stats},
        {"TC-18", "Defensive NULL-pointer safety", test_tc18_null_safety}
    };
    const size_t num_tests = sizeof(tests) / sizeof(tests[0]);
    size_t passed = 0U;
    size_t i;

    printf("=========================================================================\n");
    printf("  CS3005 Project 3 - Part A Automated Test Suite (%zu test cases)\n", num_tests);
    printf("=========================================================================\n");

    for (i = 0U; i < num_tests; ++i) {
        char detail[256];
        int ok;
        detail[0] = '\0';
        ok = tests[i].fn(detail, sizeof(detail));
        if (ok) {
            ++passed;
        }
        printf("[%s] %s - %s\n", ok ? "PASS" : "FAIL", tests[i].id, tests[i].name);
        printf("       Detail: %s\n", detail);
    }

    printf("-------------------------------------------------------------------------\n");
    printf("Summary: %zu/%zu PASSED, %zu FAILED\n", passed, num_tests, num_tests - passed);
    printf("=========================================================================\n");

    return (passed == num_tests) ? 0 : 1;
}
