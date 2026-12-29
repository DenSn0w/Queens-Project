# CS3005 Project 3: N-Queens Genetic Algorithm Solver and Experimental Analysis Platform in C

**Technical Report**  
**Course:** CS3005 Term Project  
**Team:** Student A (Denys Snihur) & Student B (Daud Magomedov)  
**Language & Standard:** C11 (`-Wall -Wextra -Wpedantic -Werror -Wshadow -O2`)  
**Repository:** `https://github.com/DenSn0w/Queens-Project`

---

## Executive Summary

This report documents the design, implementation, verification, and experimental evaluation of a configurable **N-Queens Genetic Algorithm (GA) solver and experimental analysis platform** written in portable C11. The application uses a permutation chromosome representation to enforce row and column uniqueness by construction, leaving only diagonal conflicts to be minimized to zero. Every claimed solution is checked by an independent validator that reads raw chromosome genes directly and ignores cached fitness metadata.

The platform implements both required parent selection methods (tournament selection and linear rank-based selection), two permutation-preserving crossover operators (Order Crossover as required, plus Partially Mapped Crossover as an optional extension), two permutation-preserving mutation operators (swap and inversion), generational replacement with configurable elitism, a deterministic portable 64-bit PRNG, CSV progress logging, a random-search baseline, and an automated batch experiment runner.

All four build targets (`nqueens_part_a`, `test_part_a`, `nqueens`, `test_part_b`) compile with **zero warnings** on Windows MinGW-W64 GCC 16.2.0 (as well as Linux GCC 14.2.0). The automated test suite comprises **33 test groups** (18 for Part A, 15 for Part B), all passing (`33/33`), covering normal cases, boundary values, invalid inputs, repeated permutation invariants across thousands of trials, memory isolation, evaluation-budget enforcement, and fixed-seed reproducibility.

An experimental study of **200 runs** compares four GA configurations (**A, B, C, D**) and a **random-search baseline** across board sizes **N = 4, 8, 16, and 32** with 10 deterministically generated seeds per condition and equal evaluation budgets per board size (`10,000`, `20,000`, `50,000`, and `100,000`). While all methods solved 100% of runs for `N = 4` and `N = 8`, random search solved **0/10** runs for `N = 16` and `N = 32`. Tournament selection with swap mutation rate `0.20` (Configuration D) achieved the highest observed success rates at both `N = 16` (**7/10**) and `N = 32` (**5/10**), while also attaining the lowest average remaining conflicts (**1.00**) on unsuccessful `N = 32` runs compared with **6.40** for random search.

---

## 1. Requirements & Problem Specification

The goal of CS3005 Project 3 is to build a reproducible, scientifically rigorous N-Queens solver rather than merely finding one valid 8-Queens arrangement. The required scope covers:

1. **Permutation representation & special cases:** Support at least `N = 4, 8, 16, 32` (implemented range: `N = 1..256`). Represent a board as `genes[column] = row` containing each integer `0..N-1` exactly once. Handle `N = 1` (trivial solution `[0]`), `N = 2` and `N = 3` (no mathematical solution), and nonpositive or out-of-range sizes (invalid input with clear error messages).
2. **Modular C architecture:** Separate representation, initialization, evaluation, selection, crossover, mutation, replacement, validation, logging, batch experiments, and user interaction into dedicated `.h` and `.c` modules with dynamic memory allocation, strict ownership rules, input validation, and clean deallocation.
3. **Independent validation & conflict counting:** Minimize diagonal conflict pairs where `i < j`. Independently verify every reported solution directly against the raw chromosome array.
4. **Evolutionary operators:**
   - Initialization via shuffle (Fisher–Yates), not independent random row picks.
   - Parent selection: tournament selection (configurable `k`) and rank-based selection (never raw conflict counts as roulette weights).
   - Crossover: Order Crossover (OX) implemented as required, plus Partially Mapped Crossover (PMX) as an optional extension.
   - Mutation: swap and inversion mutations with probability applied **per offspring**.
   - Replacement: generational replacement with configurable elitism (`0 <= elite_count < population_size`) supporting odd population sizes.
5. **Termination, logging & baseline:** Stop on a validated solution, generation limit, or evaluation budget. Report unsuccessful runs honestly as unsuccessful searches under the specified limits. Export per-generation CSV logs (`generation, best, avg, worst, cumulative_evaluations`). Provide a random-search baseline sharing the exact representation, evaluator, and validator.
6. **Batch experiments & scientific investigation:** Execute repeated runs across board sizes, configurations, and deterministic seeds, keeping full run records and investigating how selection method and mutation rate affect success rate and search effort.

---

## 2. Architecture & Data Structures

### 2.1 Module Separation

The codebase is organized cleanly along the Student A / Student B division, sharing a single data-model header (`include/ga_types.h`) and PRNG (`include/rng.h`):

| Layer | Header | Source | Owner | Responsibility |
|---|---|---|---|---|
| Shared contract | `ga_types.h`, `student_b_api.h` | — | Student A (extended with B notes) | Core structs, enums, status codes, public API signatures |
| PRNG | `rng.h` | `src/rng.c` | Student A | Portable deterministic 64-bit SplitMix64 + xorshift64* PRNG |
| Representation & I/O | `representation.h` | `src/representation.c` | Student A | Lifecycle, deep copy, `BoardCase`, `config_validate`, board & result formatting |
| Initialization | `initialization.h` | `src/initialization.c` | Student A | Fisher–Yates permutation shuffling |
| Fitness | `fitness.h` | `src/fitness.c` | Student A | Diagonal conflict counting, evaluation counter, population stats |
| Selection | `selection.h` | `src/selection.c` | Student A | Tournament selection & Baker linear rank-based selection (`RankSelectionTable`) |
| Validation | `validator.h` | `src/validator.c` | Student A | Independent permutation & full-solution validator |
| Crossover | `student_b_api.h` | `src/crossover.c` | Student B | OX and PMX operators, alias checking, probability-gated deep copy |
| Mutation | `student_b_api.h` | `src/mutation.c` | Student B | Swap and inversion mutations, per-offspring probability |
| Replacement | `student_b_api.h`, `part_b_internal.h` | `src/replacement.c` | Student B | Elitist sorting, odd-size spare buffer, exact-stop evaluation |
| Logging | `student_b_api.h` | `src/logging.c` | Student B | Dynamic `ProgressLog` buffer and CSV export |
| Solvers | `student_b_api.h` | `src/ga_solver.c` | Joint / Part B | `ga_run` and `random_search_run` with exact stopping & timing |
| Experiments | `student_b_api.h` | `src/batch_experiments.c` | Student B | Automated multi-config batch runner & companion progress CSV |
| Entry points | — | `src/main_part_a.c`, `src/main.c` | A / Joint | Interactive Part A console demo and unified CLI (`ga \| random \| batch`) |

### 2.2 Core Data Structures

- **`Individual`**: Holds a heap-allocated `int *genes`, `int board_size`, cached `int conflicts` (`-1` when unevaluated), and `bool is_evaluated`.
- **`Population`**: Owns a dynamically allocated array `Individual *individuals`, `int size`, and `int board_size`.
- **`GAConfig`**: Stores all algorithm parameters: `board_size`, `population_size`, `max_generations`, `max_evaluations`, `selection_method`, `tournament_size`, `rank_selection_pressure`, `crossover_method`, `crossover_prob`, `mutation_method`, `mutation_prob`, `elite_count`, and `uint64_t seed`.
- **`RunResult`**: Captures `solution_found`, `termination_reason`, an owned copy of `best_individual`, `best_conflicts`, `generations_completed`, `evaluations_performed`, `elapsed_seconds` (C11 `timespec_get`), and a snapshot of `GAConfig`.
- **`GenerationLog` / `ProgressLog`**: Stores per-generation tuples `(generation, best_conflicts, avg_conflicts, worst_conflicts, cumulative_evaluations)` in a dynamically growing array.

### 2.3 Memory Ownership & Safety Rules

Every `Individual` exclusively owns its `genes` buffer; two individuals never share writable chromosome memory. The following invariants are enforced:

- `individual_copy` checks for self-copy and allocates a temporary buffer before replacing `dst->genes`, leaving the destination intact on allocation failure.
- `population_init` frees all previously initialized individuals if a mid-loop allocation fails.
- `crossover_ox` and `crossover_pmx` explicitly reject aliased gene pointers (`c1 == c2`, or any child aliasing either parent).
- `replacement_next_generation` builds the next generation in a temporary `Population`, preserving `current_pop` untouched until all selection and copying finish. When `population_size - elite_count` is odd, one scratch `Individual` absorbs the unused second child and is freed immediately without being evaluated.
- All configuration checks guard against `NaN` via range negation (`!(x >= 0.0 && x <= 1.0)`), integer overflow before allocations (`size > SIZE_MAX / sizeof(...)`), and invalid board/parameter combinations.

### 2.4 Portable Deterministic PRNG

Rather than relying on platform-dependent `rand()`, the project implements a self-contained 64-bit PRNG in `src/rng.c`:

- **Seeding:** SplitMix64 mixes any `uint64_t` seed (including `0`) into a non-zero internal state so adjacent seeds produce independent streams.
- **Generator:** `xorshift64*` updates the 64-bit state and returns a scrambled 64-bit output.
- **Unbiased integers:** `rng_next_int(rng, bound)` uses rejection sampling with threshold `(-ubound) % ubound` to eliminate modulo bias.
- **Uniform doubles:** `rng_next_double(rng)` extracts the top 53 bits and scales by `2^-53` for a uniform IEEE-754 value in `[0.0, 1.0)`.

### 2.5 Board Representation & Console Display

For `N <= 20`, `board_print` displays the chromosome vector followed by a labeled ASCII grid with `Q` and `.` markers. For `N > 20` (such as `N = 32`), it displays the chromosome vector followed by a compact `(col, row)` coordinate list formatted eight pairs per line.

| Board Size | Classification | Behavior |
|---|---|---|
| `N <= 0` or `N > 256` | `BOARD_CASE_INVALID` | Rejected with `STATUS_ERR_INVALID_BOARD_SIZE` and explanatory message |
| `N = 1` | `BOARD_CASE_TRIVIAL` | Returns `[0]`, 0 conflicts, 1 evaluation, `TERM_TRIVIAL_SOLUTION` |
| `N = 2` or `N = 3` | `BOARD_CASE_NO_SOLUTION` | Reported honestly as `TERM_NO_SOLUTION` without executing search |
| `4 <= N <= 256` | `BOARD_CASE_SOLVABLE` | Runs GA or random search within configured limits |

---

## 3. Algorithms & Operators

### 3.1 Initialization (Fisher–Yates Shuffle)

Each initial chromosome starts from the identity permutation `[0, 1, ..., N - 1]`. For `i = N - 1` down to `1`, a uniform index `j` is drawn from `[0, i]` and `genes[i]` is swapped with `genes[j]`. This runs in $O(N)$ time, guarantees a valid permutation, and samples all $N!$ permutations uniformly.

### 3.2 Conflict Function & Independent Validator

Because every valid chromosome has exactly one queen per column and one per row, only diagonal conflicts need to be counted. Considering each pair once (`0 <= i < j < N`):

$$c(\text{genes}) = \sum_{0 \le i < j < N} \mathbf{1}\!\left[\,|\text{genes}[i] - \text{genes}[j]| = j - i\,\right]$$

For hand verification on `N = 4`:
- `[1, 3, 0, 2]` → `0` conflicts (valid solution)
- `[0, 1, 2, 3]` → all 4 queens share the main diagonal, so $\binom{4}{2} = 6$ conflicts
- `[0, 1, 3, 2]` → conflicting pairs `(0, 1)` and `(2, 3)`, so `2` conflicts
- `[1, 3, 2, 0]` → conflicting pair `(1, 2)`, so `1` conflict

The **independent validator** (`src/validator.c`) checks raw genes directly without reading `ind->conflicts` or `ind->is_evaluated`:
1. Verifies non-NULL input and `1 <= N <= 256`.
2. Allocates a `seen` boolean array and verifies every `row` lies in `[0, N - 1]` with no duplicates (one queen per row and column).
3. Independently tests all pairs `i < j` for diagonal attacks.

### 3.3 Parent Selection

Raw conflict counts **cannot** be used as roulette-wheel weights because conflicts are minimized: higher conflicts would receive higher selection probability, actively driving the population away from solutions. Two appropriate methods are implemented:

- **Tournament selection (`k = tournament_size`):** Draws `k` candidates uniformly at random (with replacement) and selects the one with the lowest conflict count. Stronger candidates win more frequently as `k` increases, while weaker candidates can still win whenever they are only paired against even weaker candidates.
- **Linear rank-based selection (Baker, 1985):** Sorts the population from worst (rank $r = 0$, highest conflicts) to best (rank $r = P - 1$, lowest conflicts; ties broken deterministically by index). With selection pressure $s \in [1.0, 2.0]$:

$$p(r) = \frac{2 - s}{P} + \frac{2r(s - 1)}{P(P - 1)}, \qquad \sum_{r=0}^{P-1} p(r) = 1$$

Because probabilities depend on **rank** rather than raw conflict magnitude, selection pressure stays well controlled even when all individuals have very close or identical conflict counts (and division by zero cannot occur). A `RankSelectionTable` is constructed once per generation in $O(P \log P)$ time and queried in $O(\log P)$ time via binary search over the cumulative distribution function (CDF).

### 3.4 Crossover Operators (OX and PMX)

A single probability draw (`rng_next_double(rng) < crossover_prob`) is made per parent pair. When skipped, both parents are deep-copied into distinct child buffers. When applied, two distinct positions `left < right` are drawn uniformly and reused for both children (swapping parent roles for Child 2). Both operators run in $O(N)$ time and preserve permutations.

#### Worked Example (`N = 8`, segment positions `2..5`, zero-based)
- `P1 = [0, 1, 2, 3, 4, 5, 6, 7]`
- `P2 = [3, 7, 5, 1, 6, 0, 2, 4]`

**Order Crossover (OX — primary required operator):**
1. Copy segment `2..5` from `P1` into Child 1: `[_, _, 2, 3, 4, 5, _, _]`.
2. Scan `P2` cyclically starting at index `6` (`(right + 1) % 8`): `2` (used), `4` (used), `3` (used), `7` (keep), `5` (used), `1` (keep), `6` (keep), `0` (keep).
3. Insert the kept sequence `[7, 1, 6, 0]` cyclically starting at index `6`:
   - index `6` ← `7`, index `7` ← `1`, index `0` ← `6`, index `1` ← `0`.
4. Result: **Child 1 = `[6, 0, 2, 3, 4, 5, 7, 1]`** (valid permutation).

**Partially Mapped Crossover (PMX — optional extension):**
1. Copy segment `2..5` from `P1` into Child 1: `[_, _, 2, 3, 4, 5, _, _]`.
2. Record mapping from copied donor genes to displaced `P2` genes: `2→5`, `3→1`, `4→6`, `5→0`.
3. Fill positions outside `2..5` from `P2`, following the mapping chain until reaching a gene not used inside the segment:
   - index `0`: `P2[0] = 3 → 1`
   - index `1`: `P2[1] = 7` (unused) → `7`
   - index `6`: `P2[6] = 2 → 5 → 0`
   - index `7`: `P2[7] = 4 → 6`
4. Result: **Child 1 = `[1, 7, 2, 3, 4, 5, 0, 6]`** (valid permutation).

### 3.5 Mutation Operators

Mutation probability (`mutation_prob`) is applied independently **per retained offspring** (not per gene). Both operators are no-ops for `N = 1`, invalidate cached fitness (`is_evaluated = false`, `conflicts = -1`), and select two distinct positions uniformly without replacement:

- **Swap mutation:** Exchanges `genes[a]` and `genes[b]`.
- **Inversion mutation:** Sorts `a < b` and reverses the inclusive segment `genes[a..b]`.

Example: `[0, 1, 2, 3, 4]` with endpoints `1` and `3` becomes `[0, 3, 2, 1, 4]` under inversion.

### 3.6 Generational Replacement, Elitism & Exact Stopping

1. Sort parents in ascending order of conflicts (tie-break by index) and deep-copy the best `elite_count` individuals into the next population. Elites keep their valid cached fitness.
2. Fill the remaining `P - elite_count` slots by selecting parent pairs, applying crossover, applying mutation per retained offspring, and invalidating offspring fitness.
3. Evaluate new offspring **one at a time** via `evaluate_until_stop` so the run halts immediately at the first independently validated zero-conflict solution or when `*eval_counter == max_evaluations`. This avoids wasting evaluations inside a final generation and prevents overshooting the budget.
4. Priority of termination reasons: validated solution found → evaluation budget exhausted → generation limit reached.
5. **Honest failure reporting:** Any unsuccessful run on a solvable board displays a clear warning stating that it was an unsuccessful search under the specified limits and does **not** prove the absence of a solution.

### 3.7 Random Search Baseline

`random_search_run` repeatedly generates an independent Fisher–Yates permutation, evaluates it using `fitness_evaluate_individual`, updates the global best, and runs the independent validator upon hitting zero conflicts. It stops at the first valid solution or exactly at `max_evaluations`, with no generation cap.

---

## 4. Testing & Verification

### 4.1 Compilation & Cross-Platform Verification

The complete codebase builds cleanly with **zero warnings** under strict C11 flags (`-std=c11 -Wall -Wextra -Wpedantic -Werror -Wshadow -O2 -lm`) on both:
- **Windows (local verification):** `gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, r3) 16.2.0`
- **Linux (Part B verification):** GCC 14.2.0 (also passed AddressSanitizer and UndefinedBehaviorSanitizer checks; LeakSanitizer could not run due to environment ptrace restrictions).

### 4.2 Automated Test Suite Summary (33/33 Passed)

**Part A Tests (`tests/test_part_a.c` — 18/18 PASS):**

| ID | Category | Verification Focus | Actual Result |
|---|---|---|---|
| TC-01 | Normal | Valid 4-Queens `[1, 3, 0, 2]` | `conflicts=0, validator=VALID_OK` |
| TC-02 | Normal | Valid 8-Queens `[0, 4, 7, 5, 2, 6, 1, 3]` | `conflicts=0, validator=VALID_OK` |
| TC-03 | Boundary | Trivial `N = 1` (`[0]`) | `classified=TRIVIAL, conflicts=0, VALID_OK` |
| TC-04 | Normal | Hand-calculated conflicts `[0,1,2,3]`, `[0,1,3,2]`, `[1,3,2,0]` | `6, 2, 1`; all flagged `DIAGONAL_CONFLICT` |
| TC-05 | Invalid | Duplicate row `[1, 1, 0, 2]` | `VALID_ERR_DUPLICATE_ROW` |
| TC-06 | Invalid | Out-of-range rows `4` and `-1` | `VALID_ERR_OUT_OF_RANGE` |
| TC-07 | Integrity | Forged `conflicts = 0` (bad) & `conflicts = 99` (good) | Ignored cached metadata in both cases |
| TC-08 | Boundary | `0, -5, 257` invalid; `2, 3` no solution; `4..64` valid | All classified and validated properly |
| TC-09 | Invalid | 14 invalid `GAConfig` variants (incl. `NaN`) | `14/14 invalid configs rejected` |
| TC-10 | Boundary | Valid edges (`pc=0/1`, `pm=0/1`, `elite=0/P-1`, `k=2/P`, `s=1/2`) | All accepted |
| TC-11 | Boundary | Odd population sizes `3, 5, 11, 51` | Passed init/eval/stats/selection |
| TC-12 | Stress | 1,000 shuffled permutations each for `N = 4, 8, 16, 32` | `4000/4000 permutations valid` |
| TC-13 | Memory | Deep copy isolation & self-copy safety | Distinct heap buffers; source intact |
| TC-14 | Budget | `fitness_evaluate_population` budget `7` on size `20` | Stopped strictly at `7` evaluations |
| TC-15 | Repro | Fixed `seed = 0` (identical) vs `seed = 1` (distinct) | Verified across pop init & 30 selections |
| TC-16 | Stats | Tournament (`k=3`, 20,000 draws) on `{0, 2, 5, 10, 20}` | `best=48.4% > worst=0.82%` (strictly ordered) |
| TC-17 | Stats | Rank-based (`s=1.5`, 50,000 draws) & all-equal ties | `max_err=0.0034` vs Baker theory; ties safe |
| TC-18 | Safety | `NULL` pointers passed to every public Part A API | Clean error codes / safe no-op frees |

**Part B & Integration Tests (`tests/test_part_b.c` — 15/15 PASS):**

| ID | Category | Verification Focus | Actual Result |
|---|---|---|---|
| B01 | Stress | OX across `N = 1, 4, 8, 16, 32, 256` | `6,000` valid children |
| B02 | Stress | PMX across `N = 1, 4, 8, 16, 32, 256` | `6,000` valid children |
| B03 | Normal/Invalid | Exact worked OX/PMX examples + buffer alias rejection | Exact match; aliases rejected |
| B04 | Boundary | `crossover_prob = 0` deep-copies parents | Independent buffers verified |
| B05 | Stress | Swap & inversion mutations | `2,000` swap + `2,000` inversion valid |
| B06 | Boundary | `mutation_prob = 0` and `N = 1` no-op | Unchanged input preserved |
| B07 | Boundary | Odd pop, rank selection, sorted elites, exact new evals | Exactly 5 new evaluations performed |
| B08 | Budget | Partial generation with `pc = 0, pm = 0` | Budget strictly honored |
| B09 | I/O | `ProgressLog` dynamic growth, CSV export, I/O error | Verified |
| B10 | Budget | Exact initial/partial budgets & generation-limit failure | Honest failure reported |
| B11 | Special | Trivial (`N = 1`), impossible (`N = 2, 3`), invalid configs | Proper `TerminationReason` |
| B12 | Repro | Fixed seed determinism & non-worsening elitist best | Identical chromosomes, counts & logs |
| B13 | Baseline | Random search eval count & unsuccessful budget stop | Exact count and honest stop |
| B14 | Integration | PMX + inversion + rank + `elite = 0` across 20 seeds | All solutions independently validated |
| B15 | Batch | Batch CSV row counts, companion progress CSV, invalid reps | Verified |

### 4.3 Interactive Console & CLI Smoke Tests (Windows)

Verified on Windows PowerShell with `build/nqueens.exe` and `build/nqueens_part_a.exe`:
- `nqueens.exe ga --n 8 --seed 42` found `[2, 5, 7, 0, 4, 6, 1, 3]` in **19 evaluations** (`0` generations, `27 µs`) and wrote a valid 2-line CSV log.
- `nqueens.exe random --n 8 --seed 42 --budget 20000` found the exact same chromosome in **19 evaluations** (`9 µs`), demonstrating shared PRNG pairing.
- `nqueens.exe ga --n 1` reported `Trivial solution (N = 1)` with `[0]` in **1 evaluation**.
- `nqueens.exe ga --n 2` reported `Solution found: NO` / `No solution exists (N = 2 or N = 3)` with `0` evaluations.
- `nqueens.exe batch --sizes 4,8 --budgets 5000,10000 --repetitions 2 --seed 42` completed 20 runs cleanly (`21` summary CSV lines, `51` progress CSV lines).
- `nqueens_part_a.exe` handled malformed menu text (`abc`), `N = 2`, population initialization, inspection, selection draws, custom chromosome validation (`1 3 0 2` → valid; `0 1 2 3` → 6 conflicts), reproducibility check, and clean exit (`0`).

---

## 5. Experimental Investigation

### 5.1 Research Question, Hypothesis & Design

**Research question:** *How do parent selection method and per-offspring swap mutation probability influence the success rate and search effort of a genetic algorithm for the N-Queens problem across increasing board sizes?*

**Working hypothesis:** Tournament selection (`k = 3`) exerts stronger selection pressure than linear rank-based selection (`s = 1.5`), potentially converging faster on larger boards, while a moderate increase in mutation probability may reduce premature stagnation in local optima (e.g., 1-conflict near-solutions).

**Controlled variables (held constant across all GA runs):**
- Population size: `P = 100`
- Crossover: Order Crossover (OX), `pc = 0.85`
- Mutation operator: Swap mutation (applied per offspring)
- Elitism: `elite_count = 2`
- Maximum generations: `100,000` (non-binding under the evaluation budgets)

**Independent variables (configurations):**

| Config | Selection Method | Mutation Operator | Mutation Probability (`pm`) |
|---|---|---|---|
| **A** (baseline) | Tournament (`k = 3`) | Swap | `0.10` |
| **B** | Linear rank-based (`s = 1.5`) | Swap | `0.10` |
| **C** | Tournament (`k = 3`) | Swap | `0.05` (lower than A) |
| **D** | Tournament (`k = 3`) | Swap | `0.20` (higher than A) |
| **Random** | N/A (independent permutations) | N/A | N/A |

**Board sizes, budgets & seeds:**
- `N = 4` (budget `10,000`), `N = 8` (`20,000`), `N = 16` (`50,000`), `N = 32` (`100,000`).
- **10 independent seeds** per `(N, repetition)` pair generated deterministically from base seed `42` via the shared PRNG. All five methods share the exact same seed set at each `N`.
- Total: **200 runs** (`160` GA runs + `40` random-search runs) and **45,822** recorded generation progress entries.
- Raw files: `experiments/results.csv`, `experiments/results.progress.csv`, and `experiments/summary.csv`.
- Reproduction command:
  ```sh
  ./build/nqueens batch --sizes 4,8,16,32 --budgets 10000,20000,50000,100000 \
      --repetitions 10 --configs A,B,C,D --seed 42 --output experiments/results.csv
  python3 scripts/analyze_experiments.py experiments
  ```

### 5.2 Results Table

In accordance with the specification, mean ± sample standard deviation (SD) of evaluations is computed **only over successful runs** and reported directly alongside the success rate. Execution time (wall-clock, excluding CSV I/O, measured on Linux x86_64 GCC 14.2.0 `-O2`) covers all 10 runs. Unsuccessful-run best conflicts cover only failed runs. `—` denotes no applicable observations (or undefined SD with fewer than 2 samples).

| N | Config | Success Rate | Successful Evals (mean ± SD) | All-Run Time (ms, mean ± SD) | Failed Best Conflicts (mean ± SD) |
|---:|---|---:|---:|---:|---:|
| 4 | A | 10/10 (100%) | 10.0 ± 9.0 | 0.007 ± 0.005 | — |
| 4 | B | 10/10 (100%) | 10.0 ± 9.0 | 0.005 ± 0.001 | — |
| 4 | C | 10/10 (100%) | 10.0 ± 9.0 | 0.005 ± 0.000 | — |
| 4 | D | 10/10 (100%) | 10.0 ± 9.0 | 0.005 ± 0.000 | — |
| 4 | Random | 10/10 (100%) | 10.0 ± 9.0 | 0.000 ± 0.000 | — |
| 8 | A | 10/10 (100%) | 275.4 ± 145.2 | 0.070 ± 0.038 | — |
| 8 | B | 10/10 (100%) | 410.2 ± 363.2 | 0.136 ± 0.139 | — |
| 8 | C | 10/10 (100%) | 360.5 ± 179.8 | 0.103 ± 0.072 | — |
| 8 | D | 10/10 (100%) | 264.4 ± 166.3 | 0.159 ± 0.332 | — |
| 8 | Random | 10/10 (100%) | 639.4 ± 402.4 | 0.065 ± 0.069 | — |
| 16 | A | 4/10 (40%) | 3,138.8 ± 818.2 | 11.720 ± 9.269 | 1.00 ± 0.00 |
| 16 | B | 4/10 (40%) | 23,157.0 ± 14,619.1 | 18.745 ± 7.783 | 1.00 ± 0.00 |
| 16 | C | 3/10 (30%) | 3,651.0 ± 1,790.8 | 13.170 ± 8.132 | 1.29 ± 0.49 |
| 16 | D | 7/10 (70%) | 8,630.9 ± 14,389.3 | 8.778 ± 9.693 | 1.00 ± 0.00 |
| 16 | Random | 0/10 (0%) | — | 10.268 ± 0.405 | 1.10 ± 0.32 |
| 32 | A | 2/10 (20%) | 76,732.0 ± 1,388.8 | 82.858 ± 10.569 | 1.38 ± 0.52 |
| 32 | B | 0/10 (0%) | — | 106.598 ± 20.553 | 2.60 ± 0.84 |
| 32 | C | 4/10 (40%) | 24,432.0 ± 14,504.7 | 61.602 ± 35.064 | 1.33 ± 0.52 |
| 32 | D | 5/10 (50%) | 7,842.0 ± 2,660.6 | 46.309 ± 42.312 | 1.00 ± 0.00 |
| 32 | Random | 0/10 (0%) | — | 72.132 ± 7.698 | 6.40 ± 1.26 |

### 5.3 Visual Analysis

![Success rates by board size and configuration](../experiments/success_rates.png)

![Search effort (successful runs only) — omit methods with 0 successes](../experiments/successful_effort.png)

![Observed convergence trajectories](../experiments/convergence.png)

**Handling runs of different lengths:** In the convergence plot, every run is plotted individually and terminates at its last actually measured cumulative evaluation count. Missing later generations from runs that stopped early are **never** silently imputed as zeros. Likewise, terminal partially evaluated generations compute `best/avg/worst` solely over evaluated individuals. The search-effort figure explicitly excludes conditions with zero successful runs and must always be read alongside the success-rate figure.

### 5.4 Discussion

1. **Did the GA outperform random search?**  
   - At `N = 4`, all methods found a solution during the initial random sample (mean `10.0` evaluations), because the solution density in $4! = 24$ permutations is $2/24 \approx 8.3\%$. Evolutionary operators were never invoked.
   - At `N = 8`, all methods achieved 100% success, but the GA variants required **264.4–410.2** mean evaluations compared with **639.4** for random search (roughly `1.6×–2.4×` fewer evaluations). Due to GA overhead at tiny runtimes, wall-clock time was slightly lower for random search.
   - At `N = 16` and `N = 32`, the advantage became decisive: random search solved **0/10** runs at both sizes, whereas GA configurations solved **3/10–7/10** at `N = 16` and up to **5/10** at `N = 32`. On unsuccessful `N = 32` runs, Configuration D stopped at **1.00** conflict on average versus **6.40** for random search.

2. **How did increasing `N` affect the observed results?**  
   Search difficulty grew rapidly despite expanding evaluation budgets (`10k → 100k`): success rates dropped from `100%` (`N = 4, 8`) to `30–70%` (`N = 16`) and `0–50%` (`N = 32`), and standard deviations across seeds widened considerably as runs became trapped in low-conflict plateaus (1–2 conflicts).

3. **Did mutation rate changes improve success, speed, or neither?**  
   Raising swap mutation from `0.10` (**A**) to `0.20` (**D**) improved observed success rate at both `N = 16` (`4/10 → 7/10`) and `N = 32` (`2/10 → 5/10`) and dramatically reduced successful-run effort at `N = 32` (`76,732 → 7,842` mean evaluations). At `N = 16`, however, A's mean among its 4 successes (`3,138.8`) was lower than D's across 7 successes (`8,630.9`, heavily skewed by one late solution). Lowering mutation to `0.05` (**C**) hurt at `N = 16` (`3/10`) yet slightly beat A at `N = 32` (`4/10`), demonstrating that small sample variance prevents claiming a universally optimal rate from 10 seeds alone.

4. **Did the selection-method comparison support the hypothesis?**  
   Partially, and consistently with the hypothesis under these settings: at `N = 16`, **B** (linear ranking, `s = 1.5`) matched **A**'s `4/10` success rate but required roughly **7.4×** more evaluations among successful runs (`23,157` vs `3,139`). At `N = 32`, **B** achieved `0/10` successes (mean failed conflicts `2.60`) versus **A**'s `2/10` (`1.38`). Under `s = 1.5`, weaker selection pressure slowed exploitation relative to `k = 3` tournament selection.

5. **Limitations:**  
   - **Sample size:** Only 10 seeds per cell; no formal statistical hypothesis test (e.g., Mann–Whitney U or Fisher's exact test) was performed.
   - **Parameter coverage:** Only one population size (`100`), one crossover (`OX`, `0.85`), one elitism count (`2`), one tournament size (`3`), and one rank pressure (`1.5`) were evaluated in the main batch. PMX and inversion mutation are implemented and unit-tested, but held outside the required comparison to isolate selection and mutation rate.
   - **Timing noise:** Wall-clock timings on sub-millisecond runs (`N = 4, 8`) reflect OS scheduling jitter rather than pure algorithmic cost.
   - **No local search / restart:** Many failed GA runs stalled at `1` conflict; adding a stagnation restart or memetic local search (optional extension) would substantially boost solve rates for `N >= 16`.

### 5.5 Independent Data Verification

All **200** run rows and **45,822** progress rows in `experiments/` were independently audited with Python (`scripts/analyze_experiments.py`): every stored best chromosome is a valid permutation, every reported conflict count matches direct recomputation, every claimed solution has zero conflicts, and every unsuccessful run reached its exact evaluation budget. Re-running the batch with the same seed reproduced all non-timing outputs identically.

---

## 6. Limitations & Future Work

- **Stagnation on larger boards (`N >= 16`):** Simple generational GAs frequently plateau at 1 conflict. Promising optional extensions include restart-on-stagnation strategies, adaptive mutation rates, and a lightweight 2-swap local search repair step.
- **Operator comparisons:** Future experiments can systematically compare OX vs PMX crossover and swap vs inversion mutation, as well as varying `tournament_size` and `rank_selection_pressure`.
- **Larger boards:** Current conflict evaluation is $O(N^2)$ per chromosome. Diagonal occupancy counters (`row + col` and `row - col + N - 1`) could reduce evaluation to $O(N)$ and enable efficient scaling to `N = 64` or `N = 100`.
- **Memory leak check on Windows:** While Part B passed AddressSanitizer and UndefinedBehaviorSanitizer on Linux, LeakSanitizer was unavailable in that sandbox environment. Running Dr. Memory or Valgrind locally can provide an additional runtime leak check.

---

## 7. Teamwork, Contributions & AI-Use Disclosure

Detailed task ownership, module-level evidence, and pending mutual review entries are tracked in [CONTRIBUTION_TABLE.md](CONTRIBUTION_TABLE.md). In summary:
- **Student A (Denys Snihur):** Shared data types & API contract, deterministic PRNG, representation/memory management/config validation, Fisher–Yates initialization, conflict evaluation & budget control, tournament & linear rank-based selection, independent validator, interactive Part A console, and 18 Part A unit tests.
- **Student B (Daud Magomedov):** OX & PMX crossover, swap & inversion mutation, generational replacement with elitism, CSV progress logging, batch experiment runner, unified CLI, 15 Part B/integration tests, and Python analysis/plotting script.
- **Joint:** Integration, Windows cross-platform build verification (`33/33` tests), experimental interpretation, technical report, and 15–20 minute demonstration video.

Both students used AI coding assistants during development as disclosed in [AI_USE_STATEMENT.md](AI_USE_STATEMENT.md), verified all generated code via strict compiler warnings, hand-calculated examples, automated unit/invariant/sanitizer tests, and independent Python auditing of all 200 experimental runs, and remain responsible for explaining and modifying the code during individual assessment.
