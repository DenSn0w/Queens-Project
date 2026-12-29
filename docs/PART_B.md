# Part B implementation and integration notes

The implementation uses the shared Part A types and RNG. All public function
signatures are unchanged. The separate integrated CLI keeps the standalone
Part A demonstration intact. The only Part A source change is adding
`<stddef.h>` to `src/rng.c` for the portable declaration of NULL.

## Crossover (OX and PMX)

One probability draw is made for each parent pair. Two distinct endpoints are
selected uniformly and sorted (inclusive segment). With no crossover, both
parents are deep-copied. Children and parents must own distinct buffers.

Example: parents P1 = [0,1,2,3,4,5,6,7], P2 = [3,7,5,1,6,0,2,4];
selected segment positions 2..5 (zero-based).
- OX copies [2,3,4,5] from P1. Scan P2 cyclically starting at position 6,
  skipping genes already copied. Remaining genes are [7,1,6,0], inserted
  cyclically outside the segment. Child = [6,0,2,3,4,5,7,1].
- PMX copies the same segment. Mapping 2->5, 3->1, 4->6, 5->0 resolves
  duplicates when filling outside positions from P2. At position 6,
  2->5->0; at position 0, 3->1; at position 7, 4->6.
  Child = [1,7,2,3,4,5,0,6].
- Child 2 uses the same segment with parent roles reversed.
Both algorithms are O(N) with bounded temporary arrays. PMX mapping chains
are disjoint paths starting outside the donor segment and cannot enter
a cycle for valid permutations. Each resulting chromosome remains a permutation.

## Mutation

Probability is per retained offspring, not per gene. Swap picks two distinct
uniform positions and exchanges their genes. Inversion picks two distinct
uniform positions, sorts them, and reverses the inclusive segment. Example:
[0,1,2,3,4] with points 1 and 3 becomes [0,3,2,1,4] by inversion;
swap exchanges only endpoints (for this length-3 segment the result happens
to be the same). For N=1 both mutations are no-ops. A changed chromosome's
cached fitness is invalidated. Mutation probability zero preserves the input.

## Replacement and memory ownership

Sort parents by ascending conflict count, tie-break by index, and copy the
requested elites into a new population. Build the rank-selection table once per
generation if rank selection is active. Select parent pairs and generate
offspring until the next population has exactly P individuals. When only one
slot remains, use a separate scratch child, which is discarded and never
evaluated. Elites keep their cached fitness; all retained non-elites are
evaluated anew, including unchanged copies. This yields a consistent budget
cost and avoids reliance on stale fitness values. Parent storage is not
overwritten or freed until all selection/copying is finished.

`replacement_next_generation` accepts an empty/zeroed or independently owned
output population and replaces it only on success. It may produce a terminal
population with unevaluated offspring if the budget or solution stops evaluation.
No further selection takes place in that case. All resources are freed on
errors; any evaluations already performed remain counted.

## Solvers and exact stopping

The initial population is generated with Fisher-Yates, then evaluated in order.
A helper calls Part A's `fitness_evaluate_individual` one individual at a time
so a run stops at the exact first independently validated zero-conflict
chromosome instead of finishing the whole generation. It never exceeds
the evaluation budget. This is a deliberate refinement of the suggested
whole-population evaluation in the integration guide.

Record generation 0 for initialization. Subsequent generation numbers count
replacement steps, including a final partially evaluated step. Statistics
use only evaluated individuals, including cached elites; unmeasured
chromosomes are excluded. The best reported final chromosome is the global
best across all measured populations (even with zero elitism).
Termination priority is validated solution, evaluation budget, then generation
limit. N=1 is solved and evaluated once; N=2 or 3 is reported as mathematically
impossible without search. Other unsuccessful runs are failures under the
chosen limits, not proof of impossibility. Random search independently draws
permutations using the same fitness function and validator until success or
the evaluation budget. The random baseline does not use generation limits.

Results use dynamically allocated gene arrays. Pass a fresh zeroed result
and call `run_result_free` when done. A progress log may be NULL or initialized
with `progress_log_init`; each run resets its count while preserving capacity.
Release it with `progress_log_free`.

## Logging and batch mode

The single-run CSV has the five specified fields. A batch writes one
summary row per (size, repetition, algorithm/configuration) and a companion
`<stem>.progress.csv` containing all GA observations. Seeds are obtained by
calling the shared PRNG once per size/repetition starting with base seed 42
(or a user-selected base seed); each method sees the same seed for that pair.
No generation values are invented for runs that stopped early.

Termination codes: 1=solution found, 2=trivial, 3=generation limit,
4=evaluation budget, 5=no mathematical solution, 6=invalid config,
7=memory error; 0 is not finished.
The summary stores a space-separated best chromosome in a quoted CSV field.
Baseline configuration ID 0 has blank GA operator fields; population and
generation limits recorded there are inherited metadata and do not constrain
random search. Time is measured using C11 `timespec_get` (wall time);
it is not part of deterministic comparisons.

## Integration status

Part A + Part B build as separate demo, solver, and test programs. The code,
tests, and results were generated/reviewed with ChatGPT; see AI-use statement.
Student review, final report and recorded demonstration remain shared work.
