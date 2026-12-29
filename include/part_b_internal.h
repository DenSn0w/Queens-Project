#ifndef PART_B_INTERNAL_H
#define PART_B_INTERNAL_H

#include "student_b_api.h"

/* Evaluate in population order; stop at the first independently valid solution
 * or the exact evaluation budget, leaving unmeasured individuals unevaluated. */
StatusCode evaluate_until_stop(Population *pop, long long *counter, long long budget);

#endif
