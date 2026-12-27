#ifndef GA_TYPES_H
#define GA_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Documented supported board size range */
#define NQUEENS_MIN_BOARD_SIZE 1
#define NQUEENS_MAX_BOARD_SIZE 256

/* Maximum board size printed as a full ASCII grid; larger boards print coordinates */
#define NQUEENS_BOARD_DISPLAY_LIMIT 20

/* Status codes returned across core modules */
typedef enum {
    STATUS_OK = 0,
    STATUS_ERR_NULL_PTR,
    STATUS_ERR_ALLOC,
    STATUS_ERR_INVALID_BOARD_SIZE,
    STATUS_ERR_NO_SOLUTION,
    STATUS_ERR_INVALID_CONFIG,
    STATUS_ERR_INVALID_ARG,
    STATUS_ERR_IO
} StatusCode;

/* Classification of N-Queens board sizes */
typedef enum {
    BOARD_CASE_INVALID = 0,
    BOARD_CASE_TRIVIAL,
    BOARD_CASE_NO_SOLUTION,
    BOARD_CASE_SOLVABLE
} BoardCase;

/* Parent selection methods (Student A) */
typedef enum {
    SELECTION_TOURNAMENT = 0,
    SELECTION_RANK = 1
} SelectionMethod;

/* Crossover methods (Student B) */
typedef enum {
    CROSSOVER_OX = 0,
    CROSSOVER_PMX = 1
} CrossoverMethod;

/* Mutation methods (Student B) */
typedef enum {
    MUTATION_SWAP = 0,
    MUTATION_INVERSION = 1
} MutationMethod;

/* Run termination reasons */
typedef enum {
    TERM_NOT_FINISHED = 0,
    TERM_SOLUTION_FOUND,
    TERM_TRIVIAL_SOLUTION,
    TERM_MAX_GENERATIONS,
    TERM_MAX_EVALUATIONS,
    TERM_NO_SOLUTION,
    TERM_INVALID_CONFIG,
    TERM_MEMORY_ERROR
} TerminationReason;

/*
 * Individual chromosome using permutation representation:
 *   genes[column] = row, with each integer 0..board_size-1 appearing once.
 * Each Individual owns its heap-allocated genes array exclusively.
 */
typedef struct {
    int *genes;
    int board_size;
    int conflicts;
    bool is_evaluated;
} Individual;

/* Population of heap-allocated individuals with identical board_size */
typedef struct {
    Individual *individuals;
    int size;
    int board_size;
} Population;

/* Full GA configuration shared by Student A and Student B modules */
typedef struct {
    int board_size;
    int population_size;
    int max_generations;
    long long max_evaluations;
    SelectionMethod selection_method;
    int tournament_size;
    double rank_selection_pressure;
    CrossoverMethod crossover_method;
    double crossover_prob;
    MutationMethod mutation_method;
    double mutation_prob;
    int elite_count;
    uint64_t seed;
} GAConfig;

/* Result of a single solver run (GA or random-search baseline) */
typedef struct {
    bool solution_found;
    TerminationReason termination_reason;
    Individual best_individual;
    int best_conflicts;
    int generations_completed;
    long long evaluations_performed;
    double elapsed_seconds;
    GAConfig config;
} RunResult;

/* Per-generation progress record (shared contract for Student B logging) */
typedef struct {
    int generation;
    int best_conflicts;
    double avg_conflicts;
    int worst_conflicts;
    long long cumulative_evaluations;
} GenerationLog;

#endif /* GA_TYPES_H */
