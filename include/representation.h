#ifndef REPRESENTATION_H
#define REPRESENTATION_H

#include <stdio.h>
#include <stddef.h>
#include "ga_types.h"

/* Board size classification and human-readable helpers */
BoardCase board_classify_size(int n);
const char *board_case_description(BoardCase board_case);
const char *status_code_to_string(StatusCode code);
const char *selection_method_to_string(SelectionMethod method);
const char *crossover_method_to_string(CrossoverMethod method);
const char *mutation_method_to_string(MutationMethod method);
const char *termination_reason_to_string(TerminationReason reason);

/* Individual lifecycle and deep copying (no shared writable memory) */
StatusCode individual_init(Individual *ind, int board_size);
void individual_free(Individual *ind);
StatusCode individual_copy(Individual *dst, const Individual *src);

/* Population lifecycle and deep copying */
StatusCode population_init(Population *pop, int size, int board_size);
void population_free(Population *pop);
StatusCode population_copy(Population *dst, const Population *src);

/* RunResult lifecycle */
StatusCode run_result_init(RunResult *res, int board_size);
void run_result_free(RunResult *res);

/* Configuration defaults and validation */
GAConfig config_create_default(int board_size);
StatusCode config_validate(const GAConfig *cfg, char *err_buf, size_t err_buf_size);

/* Console output helpers */
void board_print(FILE *out, const int *genes, int board_size);
void run_result_print(FILE *out, const RunResult *res);

#endif /* REPRESENTATION_H */
