# Part B Automated Test Report

- **Linux Environment:** Linux x86_64, GCC 14.2.0, C11, `-O2 -Wall -Wextra -Wpedantic -Werror -Wshadow`
- **Windows Environment:** Windows, WinLibs MinGW-W64 GCC 16.2.0 (`build.ps1`), C11, `-O2 -Wall -Wextra -Wpedantic -Werror -Wshadow`
- **Part A compatibility:** All 18 Part A tests pass after adding `#include <stddef.h>` to `src/rng.c`.

| ID | Test | Outcome |
|---|---|---|
| B01 | OX validity; 6,000 children across N=1,4,8,16,32,256 | PASS |
| B02 | PMX validity; 6,000 children across the same sizes | PASS |
| B03 | Exact worked examples, invalid buffer alias rejection | PASS |
| B04 | Zero crossover probability, deep copies, cached fitness | PASS |
| B05 | 2,000 swaps and 2,000 inversions, exact changed/reversed positions | PASS |
| B06 | Zero mutation and N=1 no-op | PASS |
| B07 | Odd population, rank selection, sorted elite copies, evaluation count | PASS |
| B08 | Partial generation/strict budget with both probabilities zero | PASS |
| B09 | Log capacity growth, CSV file and I/O error | PASS |
| B10 | Initial/partial budget and generation limit, honest failure | PASS |
| B11 | Trivial, impossible and invalid sizes/parameters | PASS |
| B12 | Fixed seed reproduces fitness, chromosome and log; non-worsening elite best | PASS |
| B13 | Random search first-solution evaluation count and unsuccessful budget stop | PASS |
| B14 | Integrated PMX/inversion/rank/no-elite mode across 20 seeds | PASS |
| B15 | Batch row counts, companion progress and invalid repetitions | PASS |

Total: **33/33 automated test groups passed** (18 Part A, 15 Part B) on both Linux GCC 14.2.0 and Windows MinGW-W64 GCC 16.2.0 with **0 compiler warnings**.

Additional verification:
- On Linux, the Part B suite passed with GCC AddressSanitizer and UndefinedBehaviorSanitizer enabled (LeakSanitizer could not run under environment tracing restrictions).
- On Windows, `powershell -ExecutionPolicy Bypass -File .\build.ps1` built all 4 binaries cleanly (`nqueens_part_a.exe`, `test_part_a.exe`, `nqueens.exe`, `test_part_b.exe`) and ran all 33 tests successfully. CLI smoke tests verified `nqueens.exe ga`, `random`, `batch`, and `N = 1`/`N = 2` special cases.
- The 200-run batch snapshot in `experiments/` was independently verified using Python by recalculating every final chromosome's permutation validity and conflict count.
