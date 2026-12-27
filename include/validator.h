#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "ga_types.h"

/* Result codes for independent chromosome and solution validation */
typedef enum {
    VALID_OK = 0,
    VALID_ERR_NULL_INPUT,
    VALID_ERR_INVALID_SIZE,
    VALID_ERR_OUT_OF_RANGE,
    VALID_ERR_DUPLICATE_ROW,
    VALID_ERR_DIAGONAL_CONFLICT,
    VALID_ERR_ALLOC
} ValidationStatus;

const char *validation_status_to_string(ValidationStatus status);

/*
 * Check that genes represents a valid permutation of 0..board_size-1:
 *   - non-NULL pointer and board_size in [NQUEENS_MIN_BOARD_SIZE, NQUEENS_MAX_BOARD_SIZE]
 *   - every row value within [0, board_size-1]
 *   - no duplicate row values (exactly one queen per column and row)
 */
ValidationStatus validate_permutation(const int *genes, int board_size);

/*
 * Independently verify a complete N-Queens solution directly from genes:
 *   1. Valid permutation (range check, no duplicate rows, one queen per column)
 *   2. Zero diagonal conflicts across all pairs i < j
 */
ValidationStatus validate_solution(const int *genes, int board_size);

/*
 * Independently validate an Individual's chromosome.
 * Strictly ignores ind->conflicts and ind->is_evaluated.
 */
ValidationStatus validate_individual_solution(const Individual *ind);

#endif /* VALIDATOR_H */
