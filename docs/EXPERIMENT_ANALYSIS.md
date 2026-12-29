# Experimental investigation (actual measured batch)

## Question and method

How do parent selection and per-offspring swap mutation probability influence
success and search effort? The working hypothesis was that tournament
selection may exert stronger pressure than linear ranking, and moderate
additional mutation may reduce stagnation. This is an exploratory comparison,
not a claim of statistical significance.

| Configuration | Selection | Mutation probability |
|---|---|---:|
| A | Tournament (k=3) | 0.10 |
| B | Linear ranking (pressure=1.5) | 0.10 |
| C | Tournament (k=3) | 0.05 |
| D | Tournament (k=3) | 0.20 |
| Random | Independent shuffled permutations | N/A |

GA settings: population 100, crossover OX with probability 0.85,
2 elites, swap mutation, maximum 100,000 generation steps. Evaluation budgets
are 10,000 (N=4), 20,000 (N=8), 50,000 (N=16), 100,000 (N=32).
All methods share the same budget for each N. The generation cap does not bind
in this design. Ten distinct seeds are produced for each N by the shared
deterministic PRNG initialized with base seed 42; the same seed set is used
across methods at that N. This yields 4 × 4 × 10 = 160 GA runs and
4 × 10 = 40 baseline runs (200 total).

Command from the project root:

```sh
make ga
./build/nqueens batch --sizes 4,8,16,32 --budgets 10000,20000,50000,100000 --repetitions 10 --configs A,B,C,D --seed 42 --output experiments/results.csv
python3 scripts/analyze_experiments.py experiments
```

Measured on Linux x86_64, GCC 14.2.0, C11 -O2 in a shared execution environment.
Times are wall-clock, include solver overhead and exclude CSV file writing.
Very short times are noisy and cannot establish a general timing advantage.

## Results

Successful evaluation counts include the exact evaluation where the first
valid solution is found. The evaluation mean and sample standard deviation
(SD) exclude unsuccessful runs. Execution time describes all 10 runs.
Failed-best-conflict summaries include only unsuccessful runs. A dash means
no applicable observations or undefined SD, not zero.

| N | Config | Success (of 10) | Successful evals mean ± SD | All-run time ms mean ± SD | Failed best conflicts mean ± SD |
|---:|---|---:|---:|---:|---:|
| 4 | A | 10/10 | 10.0 ± 9.0 | 0.007 ± 0.005 | — ± — |
| 4 | B | 10/10 | 10.0 ± 9.0 | 0.005 ± 0.001 | — ± — |
| 4 | C | 10/10 | 10.0 ± 9.0 | 0.005 ± 0.000 | — ± — |
| 4 | D | 10/10 | 10.0 ± 9.0 | 0.005 ± 0.000 | — ± — |
| 4 | Random | 10/10 | 10.0 ± 9.0 | 0.000 ± 0.000 | — ± — |
| 8 | A | 10/10 | 275.4 ± 145.2 | 0.070 ± 0.038 | — ± — |
| 8 | B | 10/10 | 410.2 ± 363.2 | 0.136 ± 0.139 | — ± — |
| 8 | C | 10/10 | 360.5 ± 179.8 | 0.103 ± 0.072 | — ± — |
| 8 | D | 10/10 | 264.4 ± 166.3 | 0.159 ± 0.332 | — ± — |
| 8 | Random | 10/10 | 639.4 ± 402.4 | 0.065 ± 0.069 | — ± — |
| 16 | A | 4/10 | 3138.8 ± 818.2 | 11.720 ± 9.269 | 1.00 ± 0.00 |
| 16 | B | 4/10 | 23157.0 ± 14619.1 | 18.745 ± 7.783 | 1.00 ± 0.00 |
| 16 | C | 3/10 | 3651.0 ± 1790.8 | 13.170 ± 8.132 | 1.29 ± 0.49 |
| 16 | D | 7/10 | 8630.9 ± 14389.3 | 8.778 ± 9.693 | 1.00 ± 0.00 |
| 16 | Random | 0/10 | — ± — | 10.268 ± 0.405 | 1.10 ± 0.32 |
| 32 | A | 2/10 | 76732.0 ± 1388.8 | 82.858 ± 10.569 | 1.38 ± 0.52 |
| 32 | B | 0/10 | — ± — | 106.598 ± 20.553 | 2.60 ± 0.84 |
| 32 | C | 4/10 | 24432.0 ± 14504.7 | 61.602 ± 35.064 | 1.33 ± 0.52 |
| 32 | D | 5/10 | 7842.0 ± 2660.6 | 46.309 ± 42.312 | 1.00 ± 0.00 |
| 32 | Random | 0/10 | — ± — | 72.132 ± 7.698 | 6.40 ± 1.26 |

## Interpretation

- N=4: all methods succeed on every run. All GA solutions occurred in the
  initial population, so the GA operators cannot explain performance here.
  With paired seeds, the same initial solution is found after a mean of 10
  evaluations by all methods.
- N=8: all methods achieved 100% success. The four GA variants used fewer
  evaluations on average than random search (264.4–410.2 versus 639.4).
  This does not imply lower runtime because GA has additional overhead.
- N=16: random search failed in all 10 trials, while A/B/C/D succeeded in
  4/4/3/7 trials. D achieved the highest observed success rate. Among successful
  runs, A solved with fewer mean evaluations than D, but this comparison
  conditions on success and omits their different failure rates.
- N=32: random search and B solved no runs; A solved 2, C solved 4, D solved 5.
  D also had the lowest success-conditional evaluation mean (7,842) in the
  methods with successes. For failed runs, D ended at one conflict on average
  versus 6.4 for random search, indicating a better near-solution under the
  tested budget.
- Increasing board size made search substantially harder despite increasing
  evaluation budgets. At N=16 and N=32, mutation rate 0.20 performed best by
  observed success. The lower rate 0.05 performed worse than the baseline at
  N=16 but better at N=32, so results do not support a universally optimal
  mutation rate.
- Rank vs tournament: B matched A in success at N=16 but needed more
  evaluations among successful runs. At N=32 B had zero successes while A had
  two. This is consistent with the working hypothesis under these settings;
  ten trials per cell and one rank pressure do not establish general superiority.

## Charts and limitations

![Success rates](../experiments/success_rates.png)

![Search effort (successful runs only)](../experiments/successful_effort.png)

![Observed convergence trajectories](../experiments/convergence.png)

The convergence chart draws each measured trajectory separately. A trajectory
ends at its observed last evaluation; no missing later generations are
imputed as zeros. Terminal partial-generation statistics use only evaluated
individuals. Search effort figure omits methods with no successful runs;
interpret it together with the success rate plot.

Only ten seeds per method/size were evaluated, and the settings are not
exhaustive; no formal significance test was performed. PMX and inversion are
implemented/tested but held fixed out of this particular required comparison
to isolate selection and mutation rate. The random baseline is not optimized
to solve N-Queens. Shared-environment wall-clock measurements are noisy,
especially sub-millisecond runs. The system reports failed searches honestly
and does not prove that solvable boards are impossible.

## Verification and reproducibility

All 200 run records and 45,822 progress records were checked using the
independent Python script: the stored final best chromosomes are permutations,
their diagonal conflict counts match the CSV, every claimed solution has
zero conflicts, and all runs respect the corresponding evaluation budget.
Every unsuccessful run reached that exact budget. The full batch was repeated
with the same settings: all non-timing summary fields and all progress
records matched exactly. The generated CSV and figures are supplied, not
synthetic. Students should rerun on their own system before submission.
