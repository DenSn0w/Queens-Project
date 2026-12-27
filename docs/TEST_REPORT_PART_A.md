# Part A Test Report (CS3005 Project 3)

- **Compiler:** `gcc.exe (MinGW-W64 x86_64-ucrt-posix-seh, built by Brecht Sanders, r3) 16.2.0`
- **Flags:** `-std=c11 -Wall -Wextra -Wpedantic -Werror -Wshadow -O2 -Iinclude -lm`
- **Build warnings:** `0`
- **Test binary:** `build/test_part_a.exe`
- **Result:** **18/18 PASSED, 0 FAILED**

## Automated Test Cases (`tests/test_part_a.c`)

| ID | Category | Test Case / Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| TC-01 | Normal | Known valid 4-Queens `[1, 3, 0, 2]` | `conflicts = 0`, `VALID_OK` | `conflicts=0, validator=VALID_OK` | PASS |
| TC-02 | Normal | Known valid 8-Queens `[0, 4, 7, 5, 2, 6, 1, 3]` | `conflicts = 0`, `VALID_OK` | `conflicts=0, validator=VALID_OK` | PASS |
| TC-03 | Boundary | Trivial board size `N = 1`, `[0]` | `BOARD_CASE_TRIVIAL`, `conflicts = 0`, `VALID_OK`, config accepted | `classified=TRIVIAL, conflicts=0, VALID_OK` | PASS |
| TC-04 | Normal | Hand-calculated conflicts: `[0,1,2,3]`, `[0,1,3,2]`, `[1,3,2,0]` | `6`, `2`, `1` conflicts; validator reports `VALID_ERR_DIAGONAL_CONFLICT` | `c([0,1,2,3])=6, c([0,1,3,2])=2, c([1,3,2,0])=1` | PASS |
| TC-05 | Invalid | Duplicate row values `[1, 1, 0, 2]` | `VALID_ERR_DUPLICATE_ROW` from permutation & solution validators | `detected VALID_ERR_DUPLICATE_ROW` | PASS |
| TC-06 | Invalid | Out-of-range rows `[1, 4, 0, 2]` and `[-1, 3, 0, 2]` | `VALID_ERR_OUT_OF_RANGE` | `row=4 and row=-1 rejected as OUT_OF_RANGE` | PASS |
| TC-07 | Security / Integrity | Forged `conflicts = 0` on `[0,1,2,3]`, forged `conflicts = 99` on `[1,3,0,2]` | Validator ignores stored metadata; rejects invalid, accepts valid | `ignored forged conflicts=0 and conflicts=99` | PASS |
| TC-08 | Boundary / Invalid | Board sizes `0, -5, 257` (invalid), `2, 3` (no solution), `4, 8, 16, 32, 64` (valid) | Exact `BoardCase` classification & matching `config_validate` status | `0,-5,257=INVALID; 2,3=NO_SOLUTION; 4,8,16,32,64=OK` | PASS |
| TC-09 | Invalid | 14 invalid `GAConfig` variants (pop<2, bad elite, probs outside `[0,1]` / NaN, bad `k`/`s`, zero limits) | All 14 rejected | `14/14 invalid configs rejected` | PASS |
| TC-10 | Boundary | Valid edge params (`pc = 0/1`, `pm = 0/1`, `elite = 0/P-1`, `k = 2/P`, `s = 1.0/2.0`) | All accepted | `pc=0/1, pm=0/1, elite=0/P-1, k=2/P, s=1/2 accepted` | PASS |
| TC-11 | Boundary | Odd population sizes `3, 5, 11, 51` | Init, eval, stats, tournament & rank selection succeed with valid indices | `sizes 3, 5, 11, 51 passed init/eval/stats/selection` | PASS |
| TC-12 | Invariant Stress | `init_individual_permutation` × 1,000 for each `N ∈ {4, 8, 16, 32}` (4,000 total) | 100% valid permutations; evaluation metadata reset | `4000/4000 permutations valid (N=4,8,16,32)` | PASS |
| TC-13 | Memory Safety | Deep copy (`population_copy`), mutation isolation, self-copy (`individual_copy`, `population_copy`) | Distinct heap pointers; mutating copy leaves source unchanged; self-copy safe | `distinct heap buffers, mutation isolated, self-copy safe` | PASS |
| TC-14 | Budget | `fitness_evaluate_population` on 20 individuals with `max_evaluations = 7` | Evaluates exactly 7 individuals and stops | `stopped strictly at budget=7 (20 individuals)` | PASS |
| TC-15 | Reproducibility | Two populations & 30 tournament draws with `seed = 0`, plus comparison with `seed = 1` | Same seed produces identical sequence; different seed differs | `seed=0 reproducible, seed=1 distinct` | PASS |
| TC-16 | Statistical | Tournament selection (`k = 3`, 20,000 draws) on conflicts `{0, 2, 5, 10, 20}` | Strict monotonic ordering favoring fewer conflicts; worst retains >0% chance | `best=48.4% > worst=0.82% (strictly ordered)` | PASS |
| TC-17 | Statistical / Boundary | Rank-based selection (`s = 1.5`, 50,000 draws) vs Baker's `[0.30, 0.25, 0.20, 0.15, 0.10]`; all-equal ties `{4,4,4,4,4}` | Max probability error `< 0.02`; ties handled without division by zero | `max_err=0.0034 vs [0.30,0.25,0.20,0.15,0.10], ties safe` | PASS |
| TC-18 | Defensive | `NULL` pointers passed to all public Part A APIs | Clean error codes / safe no-op frees, no crashes | `all public APIs safely handled NULL inputs` | PASS |

## Interactive Console Smoke Test (`build/nqueens_part_a.exe`)

Tested via scripted stdin covering:
- Malformed menu input (`abc`) → rejected safely with prompt retry.
- `N = 2` in option 1 → reported `"No solution exists mathematically for N = 2 or N = 3."` and kept previous config unchanged.
- Option 2 (`N = 8, pop = 100, seed = 42`) → initialized and evaluated 100 permutations (`best: 0, avg: 5.03, worst: 11`), found valid board `[2, 5, 7, 0, 4, 6, 1, 3]`, independently verified `VALID`.
- Option 3 (inspect `#0`) → displayed `[4, 1, 0, 7, 3, 6, 5, 2]` with `conflicts=4`, validator reported `INVALID (diagonal conflict detected)`.
- Option 4 (Tournament selection, 5,000 draws) → best `#18` (`conflicts=0`) selected 135 times (2.70%), worst `#31` (`conflicts=11`) selected 0 times (0.00%).
- Option 5 (custom chromosome `N = 4`, `1 3 0 2`) → passed permutation check, `0` conflicts, full solution validation `VALID`, printed 4×4 ASCII board.
- Option 6 (reproducibility check) → `IDENTICAL (PASS)`.
- Option 0 → exited cleanly with exit code `0`.

*(Note: During Student B integration, additional test cases will be added for crossover, mutation, elitism, `pc = 0`/`pm = 0` offspring behavior, termination reasons, and the random-search baseline.)*
