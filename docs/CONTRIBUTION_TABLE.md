# Contribution Table (CS3005 Project 3)

| Task or module | Main contributor | Reviewer | Evidence |
|---|---|---|---|
| Shared types & API contract (`ga_types.h`, `student_b_api.h`) | Student A | Student B *(pending)* | `include/ga_types.h`, `include/student_b_api.h`, `docs/INTEGRATION_GUIDE.md` |
| Deterministic portable PRNG (`rng`) | Student A | Student B *(pending)* | `include/rng.h`, `src/rng.c`, `TC-15` |
| Representation, deep copy, config validation & board display | Student A | Student B *(pending)* | `include/representation.h`, `src/representation.c`, `TC-03`, `TC-08`–`TC-11`, `TC-13`, `TC-18` |
| Permutation initialization (Fisher–Yates shuffle) | Student A | Student B *(pending)* | `include/initialization.h`, `src/initialization.c`, `TC-12` |
| Diagonal conflict evaluation, budget & stats (`fitness`) | Student A | Student B *(pending)* | `include/fitness.h`, `src/fitness.c`, `TC-01`–`TC-04`, `TC-14` |
| Parent selection (Tournament & Linear Rank-based) | Student A | Student B *(pending)* | `include/selection.h`, `src/selection.c`, `TC-16`, `TC-17` |
| Independent solution validator (`validator`) | Student A | Student B *(pending)* | `include/validator.h`, `src/validator.c`, `TC-05`–`TC-07` |
| Part A interactive console demo & automated test suite | Student A | Student B *(pending)* | `src/main_part_a.c`, `tests/test_part_a.c`, `docs/TEST_REPORT_PART_A.md` |
| Crossover (OX/PMX) & Mutation (Swap/Inversion) | Student B scope (AI-assisted draft) | Student A *(pending)* | src/crossover.c, src/mutation.c, B01–B06 |
| Generational replacement & elitism | Student B scope (AI-assisted draft) | Student A *(pending)* | src/replacement.c, B07–B08 |
| Progress logging (CSV export) & batch experiments | Student B scope (AI-assisted draft) | Student A *(pending)* | src/logging.c, src/batch_experiments.c, B09/B15, experiments/ |
| Integrated GA solver, Random Search baseline, tests and experimental analysis | Joint scope (AI-assisted integration draft) | Both students *(pending)* | src/ga_solver.c, src/main.c, tests/test_part_b.c, docs/EXPERIMENT_ANALYSIS.md |
| Final report and recorded demonstration | Both students | Both students *(pending)* | Not yet completed |

Part B and integration were generated with ChatGPT and tested in its execution environment; this table is a draft of task ownership, not a claim that students personally authored or reviewed the code. Update it after actual student review.
