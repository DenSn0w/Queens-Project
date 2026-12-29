# Contribution Table (CS3005 Project 3)

| Task or module | Main contributor | Reviewer | Evidence |
|---|---|---|---|
| Shared types & API contract (`ga_types.h`, `student_b_api.h`) | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/ga_types.h`, `include/student_b_api.h`, commit `5381125`, PR #1 |
| Deterministic portable PRNG (`rng`) | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/rng.h`, `src/rng.c`, `TC-15`, commit `5381125`, `<stddef.h>` fix in `51b821d` |
| Representation, deep copy, config validation & board display | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/representation.h`, `src/representation.c`, `TC-03`, `TC-08`–`TC-11`, `TC-13`, `TC-18`, commit `5381125` |
| Permutation initialization (Fisher–Yates shuffle) | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/initialization.h`, `src/initialization.c`, `TC-12`, commit `5381125` |
| Diagonal conflict evaluation, budget & stats (`fitness`) | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/fitness.h`, `src/fitness.c`, `TC-01`–`TC-04`, `TC-14`, commit `5381125` |
| Parent selection (Tournament & Linear Rank-based) | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/selection.h`, `src/selection.c`, `TC-16`, `TC-17`, commit `5381125` |
| Independent solution validator (`validator`) | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `include/validator.h`, `src/validator.c`, `TC-05`–`TC-07`, commit `5381125` |
| Part A interactive console demo & automated test suite | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | `src/main_part_a.c`, `tests/test_part_a.c`, `docs/TEST_REPORT_PART_A.md`, commit `5381125` |
| Crossover (`OX`/`PMX`) & Mutation (`Swap`/`Inversion`) | Daud Magomedov (`Daud05`, Student B) | Denys Snihur (`DenSn0w`, Student A) | `src/crossover.c`, `src/mutation.c`, `B01`–`B06`, commit `51b821d` (PR #1) |
| Generational replacement, elitism & odd-size handling | Daud Magomedov (`Daud05`, Student B) | Denys Snihur (`DenSn0w`, Student A) | `src/replacement.c`, `include/part_b_internal.h`, `B07`–`B08`, commit `51b821d` (PR #1) |
| Progress logging (CSV export) & batch experiments | Daud Magomedov (`Daud05`, Student B) | Denys Snihur (`DenSn0w`, Student A) | `src/logging.c`, `src/batch_experiments.c`, `B09`/`B15`, `experiments/`, commit `51b821d` (PR #1) |
| Integrated GA solver, Random Search baseline, CLI & Part B tests | Daud Magomedov (`Daud05`, Student B) | Denys Snihur (`DenSn0w`, Student A) | `src/ga_solver.c`, `src/main.c`, `tests/test_part_b.c`, `scripts/analyze_experiments.py`, commit `51b821d` (PR #1) |
| Integration merge, Windows GCC 16.2 verification & submission docs | Denys Snihur (`DenSn0w`, Student A) | Daud Magomedov (`Daud05`, Student B) | Merge PR #1 (`3f67570`), `docs/TEST_REPORT_PART_B.md`, `docs/TECHNICAL_REPORT.md`, `docs/VIDEO_DEMO_SCRIPT.md` |
| Final report review & two-part recorded demonstration | Both students | Both students | `docs/TECHNICAL_REPORT.md`, `docs/VIDEO_DEMO_SCRIPT.md`, recorded demo video |

Repository: `https://github.com/DenSn0w/Queens-Project`  
AI tools used during development are disclosed in [AI_USE_STATEMENT.md](AI_USE_STATEMENT.md).
