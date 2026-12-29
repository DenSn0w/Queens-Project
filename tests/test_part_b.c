#include "student_b_api.h"
#include "representation.h"
#include "initialization.h"
#include "fitness.h"
#include "validator.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define OK(call) assert((call) == STATUS_OK)
static int passed;

static void pass(const char *name) {
    ++passed;
    printf("[PASS] B%02d - %s\n", passed, name);
}

static void allocate_four(Individual *p1, Individual *p2, Individual *c1, Individual *c2, int n) {
    OK(individual_init(p1, n)); OK(individual_init(p2, n));
    OK(individual_init(c1, n)); OK(individual_init(c2, n));
}
static void free_four(Individual *p1, Individual *p2, Individual *c1, Individual *c2) {
    individual_free(p1); individual_free(p2); individual_free(c1); individual_free(c2);
}

static void crossover_invariants(CrossoverMethod method) {
    Rng rng;
    rng_seed(&rng, 634);
    const int sizes[] = {1, 4, 8, 16, 32, 256};
    for (size_t j = 0; j < sizeof(sizes)/sizeof(sizes[0]); ++j) {
        int n = sizes[j];
        Individual a, b, x, y;
        allocate_four(&a, &b, &x, &y, n);
        for (int i = 0; i < 500; ++i) {
            OK(init_individual_permutation(&a, &rng));
            OK(init_individual_permutation(&b, &rng));
            int original_a[NQUEENS_MAX_BOARD_SIZE], original_b[NQUEENS_MAX_BOARD_SIZE];
            memcpy(original_a, a.genes, (size_t)n * sizeof(int));
            memcpy(original_b, b.genes, (size_t)n * sizeof(int));
            x.is_evaluated = y.is_evaluated = true;
            OK(method == CROSSOVER_OX ? crossover_ox(&a, &b, &x, &y, &rng) :
                                       crossover_pmx(&a, &b, &x, &y, &rng));
            assert(validate_permutation(x.genes, n) == VALID_OK);
            assert(validate_permutation(y.genes, n) == VALID_OK);
            assert(!x.is_evaluated && x.conflicts == -1 && !y.is_evaluated && y.conflicts == -1);
            assert(x.genes != a.genes && x.genes != b.genes && x.genes != y.genes);
            if (n > 1) OK(mutation_swap(&x, &rng));
            assert(!memcmp(a.genes, original_a, (size_t)n * sizeof(int)));
            assert(!memcmp(b.genes, original_b, (size_t)n * sizeof(int)));
        }
        free_four(&a, &b, &x, &y);
    }
}

static void test_worked_crossovers(void) {
    Individual a,b,x,y;
    allocate_four(&a,&b,&x,&y,8);
    int p1[]={0,1,2,3,4,5,6,7}, p2[]={3,7,5,1,6,0,2,4};
    memcpy(a.genes,p1,sizeof p1); memcpy(b.genes,p2,sizeof p2);
    /* Find a seed that chooses the inclusive segment [2, 5]. */
    uint64_t seed = 0;
    for (;; ++seed) {
        Rng r; rng_seed(&r,seed);
        int l=rng_next_int(&r,8), h=rng_next_int(&r,7);
        if(h>=l) ++h;
        if((l==2 && h==5)||(l==5 && h==2)) break;
    }
    Rng rng; rng_seed(&rng,seed);
    OK(crossover_ox(&a,&b,&x,&y,&rng));
    int expected_ox[]={6,0,2,3,4,5,7,1};
    /* Second parent scan from index 6: 2(skip),4(skip),3(skip),7,5(skip),1,6,0. */
    assert(!memcmp(x.genes,expected_ox,sizeof expected_ox));
    rng_seed(&rng,seed);
    OK(crossover_pmx(&a,&b,&x,&y,&rng));
    /* mappings 2->5->0, 3->1, 4->6, 5->0. */
    int expected_pmx[]={1,7,2,3,4,5,0,6};
    assert(!memcmp(x.genes,expected_pmx,sizeof expected_pmx));
    assert(crossover_pmx(&a,&b,&a,&y,&rng)==STATUS_ERR_INVALID_ARG);
    free_four(&a,&b,&x,&y);
    pass("Worked OX/PMX examples and alias rejection");
}

static void test_zero_crossover(void) {
    Individual a,b,x,y; allocate_four(&a,&b,&x,&y,8);
    Rng rng; rng_seed(&rng,77);
    OK(init_individual_permutation(&a,&rng)); OK(init_individual_permutation(&b,&rng));
    OK(fitness_evaluate_individual(&a,NULL)); OK(fitness_evaluate_individual(&b,NULL));
    GAConfig cfg=config_create_default(8); cfg.crossover_prob=0;
    OK(crossover_apply(&a,&b,&x,&y,&cfg,&rng));
    assert(!memcmp(x.genes,a.genes,8*sizeof(int)) && !memcmp(y.genes,b.genes,8*sizeof(int)));
    assert(x.genes!=a.genes && y.genes!=b.genes && x.conflicts==a.conflicts && x.is_evaluated);
    free_four(&a,&b,&x,&y); pass("Zero crossover probability deep-copies parents");
}

static void test_mutations(void) {
    Individual a; OK(individual_init(&a,32));
    Rng rng; rng_seed(&rng,123);
    for (int i=0;i<2000;++i) {
        OK(init_individual_permutation(&a,&rng));
        int old[32]; memcpy(old,a.genes,sizeof old);
        OK(fitness_evaluate_individual(&a,NULL));
        OK(mutation_swap(&a,&rng));
        int changed=0;
        for (int j=0;j<32;++j) if(old[j]!=a.genes[j]) ++changed;
        assert(changed==2 && validate_permutation(a.genes,32)==VALID_OK);
        assert(!a.is_evaluated && a.conflicts==-1);
        memcpy(old,a.genes,sizeof old);
        OK(fitness_evaluate_individual(&a,NULL));
        OK(mutation_inversion(&a,&rng));
        int l=0,h=31;
        while(l<32 && old[l]==a.genes[l]) ++l;
        while(h>=0 && old[h]==a.genes[h]) --h;
        assert(l<h);
        for(int j=l;j<=h;++j) assert(a.genes[j]==old[h-(j-l)]);
        assert(validate_permutation(a.genes,32)==VALID_OK && !a.is_evaluated && a.conflicts==-1);
    }
    individual_free(&a); pass("2,000 swap and 2,000 inversion invariant checks");
}
static void test_zero_mutation(void) {
    Individual a; OK(individual_init(&a,8)); OK(fitness_evaluate_individual(&a,NULL));
    GAConfig cfg=config_create_default(8); cfg.mutation_prob=0;
    Rng rng; rng_seed(&rng,34);
    int old[8]; memcpy(old,a.genes,sizeof old); int conflicts=a.conflicts;
    OK(mutation_apply(&a,&cfg,&rng));
    assert(!memcmp(old,a.genes,sizeof old) && a.is_evaluated && a.conflicts==conflicts);
    individual_free(&a);
    OK(individual_init(&a,1)); OK(mutation_swap(&a,&rng)); OK(mutation_inversion(&a,&rng));
    assert(a.genes[0]==0); individual_free(&a);
    pass("Zero mutation probability and N=1 no-op");
}

static void test_replacement(void) {
    GAConfig cfg=config_create_default(32); cfg.population_size=7; cfg.elite_count=2;
    cfg.selection_method=SELECTION_RANK; cfg.max_evaluations=1000;
    Population pop={0}, next={0}; Rng rng; rng_seed(&rng,91);
    long long count=0;
    OK(population_init(&pop,7,32)); OK(init_population(&pop,&rng));
    OK(fitness_evaluate_population(&pop,&count,1000,NULL));
    int best=fitness_find_best_index(&pop), second=-1;
    for(int i=0;i<7;++i) if(i!=best && (second<0 || pop.individuals[i].conflicts<pop.individuals[second].conflicts)) second=i;
    OK(replacement_next_generation(&pop,&next,&cfg,&rng,&count));
    assert(next.size==7 && count==12);
    assert(!memcmp(next.individuals[0].genes,pop.individuals[best].genes,32*sizeof(int)));
    assert(!memcmp(next.individuals[1].genes,pop.individuals[second].genes,32*sizeof(int)));
    for(int i=0;i<7;++i) {
        assert(next.individuals[i].is_evaluated && validate_permutation(next.individuals[i].genes,32)==VALID_OK);
        for(int j=0;j<7;++j) assert(next.individuals[i].genes!=pop.individuals[j].genes);
    }
    population_free(&pop); population_free(&next);
    pass("Odd population, rank selection, sorted elites and exactly five new evaluations");
}

static void test_replacement_budget(void) {
    GAConfig cfg=config_create_default(32); cfg.population_size=5; cfg.elite_count=1;
    cfg.max_evaluations=6; cfg.crossover_prob=cfg.mutation_prob=0;
    Population pop={0}, next={0}; Rng rng; rng_seed(&rng,9); long long count=0;
    OK(population_init(&pop,5,32)); OK(fitness_evaluate_population(&pop,&count,6,NULL));
    OK(replacement_next_generation(&pop,&next,&cfg,&rng,&count));
    assert(count==6 && next.individuals[0].is_evaluated && next.individuals[1].is_evaluated);
    for(int i=2;i<5;++i) assert(!next.individuals[i].is_evaluated);
    population_free(&pop); population_free(&next);
    pass("Partial generation respects budget even with crossover/mutation disabled");
}

static void test_logging(void) {
    ProgressLog log={0}; OK(progress_log_init(&log,1));
    for(int i=0;i<40;++i) {
        GenerationLog e={i,1,2.25,4,i+1}; OK(progress_log_append(&log,&e));
    }
    assert(log.count==40 && log.capacity>=40 && log.entries[39].generation==39);
    OK(progress_log_export_csv(&log,"build/test_progress.csv"));
    FILE *f=fopen("build/test_progress.csv","r"); assert(f);
    char line[256]; int lines=0; while(fgets(line,sizeof line,f)) ++lines; fclose(f);
    assert(lines==41);
    assert(progress_log_export_csv(&log,"build/missing-dir/out.csv")==STATUS_ERR_IO);
    progress_log_free(&log); assert(!log.entries && !log.count);
    pass("CSV log growth, export and I/O error handling");
}

static void assert_result_valid(const RunResult *r) {
    if(r->best_conflicts>=0) {
        assert(validate_permutation(r->best_individual.genes,r->config.board_size)==VALID_OK);
        assert(fitness_count_conflicts(r->best_individual.genes,r->config.board_size)==r->best_conflicts);
        assert(r->solution_found==(r->best_conflicts==0));
    }
    if(r->solution_found) assert(validate_individual_solution(&r->best_individual)==VALID_OK);
    assert(r->evaluations_performed<=r->config.max_evaluations);
}
static void test_solver_limits(void) {
    GAConfig cfg=config_create_default(32); cfg.max_evaluations=1;
    RunResult r={0}; ProgressLog log={0};
    OK(ga_run(&cfg,&r,&log)); assert_result_valid(&r);
    assert(!r.solution_found && r.termination_reason==TERM_MAX_EVALUATIONS && r.evaluations_performed==1);
    assert(log.count==1 && log.entries[0].cumulative_evaluations==1);
    run_result_free(&r);
    cfg.population_size=5; cfg.elite_count=1; cfg.max_evaluations=6;
    OK(ga_run(&cfg,&r,&log)); assert_result_valid(&r);
    assert(!r.solution_found && r.evaluations_performed==6 && log.count==2);
    run_result_free(&r);
    cfg.max_generations=1; cfg.max_evaluations=1000;
    OK(ga_run(&cfg,&r,&log)); assert_result_valid(&r);
    assert(!r.solution_found && r.termination_reason==TERM_MAX_GENERATIONS && r.generations_completed==1);
    assert(r.evaluations_performed==9);
    run_result_free(&r); progress_log_free(&log);
    pass("Exact initial/partial generation budgets and generation-limit failure");
}
static void test_special_cases(void) {
    RunResult r={0}; GAConfig cfg=config_create_default(1); ProgressLog log={0};
    OK(ga_run(&cfg,&r,&log)); assert(r.solution_found && r.termination_reason==TERM_TRIVIAL_SOLUTION && log.count==1);
    assert_result_valid(&r); run_result_free(&r);
    for(int n=2;n<=3;++n) {
        cfg.board_size=n; OK(ga_run(&cfg,&r,&log));
        assert(!r.solution_found && r.termination_reason==TERM_NO_SOLUTION && r.evaluations_performed==0 && log.count==0);
        run_result_free(&r);
        OK(random_search_run(&cfg,&r)); assert(r.termination_reason==TERM_NO_SOLUTION); run_result_free(&r);
    }
    cfg.board_size=0; assert(ga_run(&cfg,&r,&log)==STATUS_ERR_INVALID_BOARD_SIZE);
    assert(r.termination_reason==TERM_INVALID_CONFIG); run_result_free(&r);
    cfg.board_size=8; cfg.elite_count=cfg.population_size;
    assert(ga_run(&cfg,&r,&log)==STATUS_ERR_INVALID_CONFIG); run_result_free(&r);
    progress_log_free(&log);
    pass("Trivial, impossible and invalid parameter handling");
}
static void test_seed(void) {
    GAConfig cfg=config_create_default(16); cfg.max_evaluations=5000;
    RunResult a={0}, b={0}; ProgressLog x={0}, y={0};
    OK(ga_run(&cfg,&a,&x)); OK(ga_run(&cfg,&b,&y));
    assert(a.solution_found==b.solution_found && a.evaluations_performed==b.evaluations_performed);
    assert(a.best_conflicts==b.best_conflicts && !memcmp(a.best_individual.genes,b.best_individual.genes,16*sizeof(int)));
    assert(x.count==y.count);
    for(size_t i=0;i<x.count;++i) {
        assert(x.entries[i].generation==y.entries[i].generation);
        assert(x.entries[i].best_conflicts==y.entries[i].best_conflicts);
        assert(x.entries[i].avg_conflicts==y.entries[i].avg_conflicts);
        assert(x.entries[i].worst_conflicts==y.entries[i].worst_conflicts);
        assert(x.entries[i].cumulative_evaluations==y.entries[i].cumulative_evaluations);
        if(i) assert(x.entries[i].best_conflicts<=x.entries[i-1].best_conflicts);
    }
    run_result_free(&a); run_result_free(&b); progress_log_free(&x); progress_log_free(&y);
    pass("Deterministic chromosomes, fitness counts and logging; elitist best never worsens");
}
static void test_baseline(void) {
    GAConfig cfg=config_create_default(4); cfg.max_evaluations=10000;
    RunResult a={0},b={0};
    OK(random_search_run(&cfg,&a)); OK(random_search_run(&cfg,&b)); assert_result_valid(&a);
    assert(a.solution_found && a.evaluations_performed==b.evaluations_performed);
    Rng rng; rng_seed(&rng,cfg.seed); Individual candidate; OK(individual_init(&candidate,4));
    long long count=0;
    do { OK(init_individual_permutation(&candidate,&rng)); OK(fitness_evaluate_individual(&candidate,&count)); } while(candidate.conflicts!=0 && count<cfg.max_evaluations);
    assert(count==a.evaluations_performed);
    individual_free(&candidate); run_result_free(&a); run_result_free(&b);
    cfg.board_size=32; cfg.max_evaluations=13;
    OK(random_search_run(&cfg,&a)); assert_result_valid(&a);
    assert(a.termination_reason==TERM_MAX_EVALUATIONS && a.evaluations_performed==13);
    run_result_free(&a); pass("Random search counts evaluations to first solution and reports failure");
}
static void test_full_operators(void) {
    GAConfig cfg=config_create_default(8); cfg.population_size=11; cfg.elite_count=0;
    cfg.selection_method=SELECTION_RANK; cfg.crossover_method=CROSSOVER_PMX; cfg.mutation_method=MUTATION_INVERSION;
    cfg.max_evaluations=2000;
    RunResult r={0};
    for(uint64_t seed=0;seed<20;++seed) {
        cfg.seed=seed; OK(ga_run(&cfg,&r,NULL)); assert_result_valid(&r);
        assert(r.best_conflicts>=0); run_result_free(&r);
    }
    pass("Integrated PMX/inversion/rank/no-elitism runs validated across 20 seeds");
}
static void test_batch(void) {
    int sizes[]={4,8}; long long budgets[]={7,11};
    GAConfig configs[]={config_create_default(4),config_create_default(4)};
    configs[1].selection_method=SELECTION_RANK;
    BatchConfig b={sizes,2,2,42,configs,2,budgets,true,"build/test_batch.csv"};
    OK(batch_run_experiments(&b));
    FILE *f=fopen(b.output_csv_path,"r"); assert(f);
    int lines=0; char buffer[2048]; while(fgets(buffer,sizeof buffer,f)) ++lines; fclose(f);
    assert(lines==13);
    f=fopen("build/test_batch.progress.csv","r"); assert(f); fclose(f);
    b.repetitions=0; assert(batch_run_experiments(&b)==STATUS_ERR_INVALID_ARG);
    pass("Batch CSV records all configurations, sizes, repetitions and baseline");
}
int main(void) {
    crossover_invariants(CROSSOVER_OX); pass("OX: 6,000 valid children over sizes 1..256");
    crossover_invariants(CROSSOVER_PMX); pass("PMX: 6,000 valid children over sizes 1..256");
    test_worked_crossovers(); test_zero_crossover(); test_mutations(); test_zero_mutation();
    test_replacement(); test_replacement_budget(); test_logging(); test_solver_limits();
    test_special_cases(); test_seed(); test_baseline(); test_full_operators(); test_batch();
    printf("Part B: %d/15 PASSED\n",passed);
    return 0;
}
