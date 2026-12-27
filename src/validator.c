#include "validator.h"

#include <stdlib.h>

const char *validation_status_to_string(ValidationStatus status) {
    switch (status) {
        case VALID_OK:
            return "VALID (no duplicates, in range, zero diagonal conflicts)";
        case VALID_ERR_NULL_INPUT:
            return "INVALID (NULL input pointer)";
        case VALID_ERR_INVALID_SIZE:
            return "INVALID (board size out of supported range)";
        case VALID_ERR_OUT_OF_RANGE:
            return "INVALID (row value out of [0, N-1] range)";
        case VALID_ERR_DUPLICATE_ROW:
            return "INVALID (duplicate row value detected)";
        case VALID_ERR_DIAGONAL_CONFLICT:
            return "INVALID (diagonal conflict detected)";
        case VALID_ERR_ALLOC:
            return "INVALID (temporary memory allocation failed)";
        default:
            return "INVALID (unknown validation error)";
    }
}

ValidationStatus validate_permutation(const int *genes, int board_size) {
    unsigned char *seen;
    int col;

    if (genes == NULL) {
        return VALID_ERR_NULL_INPUT;
    }
    if (board_size < NQUEENS_MIN_BOARD_SIZE || board_size > NQUEENS_MAX_BOARD_SIZE) {
        return VALID_ERR_INVALID_SIZE;
    }

    seen = (unsigned char *)calloc((size_t)board_size, sizeof(unsigned char));
    if (seen == NULL) {
        return VALID_ERR_ALLOC;
    }

    /* Check row range and uniqueness (each column index appears once by array layout) */
    for (col = 0; col < board_size; ++col) {
        int row = genes[col];
        if (row < 0 || row >= board_size) {
            free(seen);
            return VALID_ERR_OUT_OF_RANGE;
        }
        if (seen[row] != 0U) {
            free(seen);
            return VALID_ERR_DUPLICATE_ROW;
        }
        seen[row] = 1U;
    }

    free(seen);
    return VALID_OK;
}

ValidationStatus validate_solution(const int *genes, int board_size) {
    ValidationStatus perm_status;
    int i;
    int j;

    perm_status = validate_permutation(genes, board_size);
    if (perm_status != VALID_OK) {
        return perm_status;
    }

    /* Independently check every pair (i, j) with i < j for diagonal conflicts */
    for (i = 0; i < board_size; ++i) {
        for (j = i + 1; j < board_size; ++j) {
            int row_diff = genes[i] - genes[j];
            if (row_diff < 0) {
                row_diff = -row_diff;
            }
            if (row_diff == (j - i)) {
                return VALID_ERR_DIAGONAL_CONFLICT;
            }
        }
    }

    return VALID_OK;
}

ValidationStatus validate_individual_solution(const Individual *ind) {
    if (ind == NULL) {
        return VALID_ERR_NULL_INPUT;
    }
    /* Deliberately ignores ind->conflicts and ind->is_evaluated */
    return validate_solution(ind->genes, ind->board_size);
}
