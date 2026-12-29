# AI-Use Statement (CS3005 Project 3)

## Tools Used
- **Antigravity (Google DeepMind coding assistant)** — used for Part A development, Windows cross-platform build/test verification, technical report drafting, and video demo scripting.
- **ChatGPT (OpenAI)** — used for Part B development, solver integration, batch experiment execution on Linux, and generation of analysis plots/scripts.

## Main Purposes
- **Part A (Antigravity):** Designing the modular C11 architecture and shared header contract (`ga_types.h`, `student_b_api.h`), generating initial implementations of `rng`, `representation`, `initialization`, `fitness`, `selection`, `validator`, and `main_part_a`, writing the 18-case unit/invariant test suite (`tests/test_part_a.c`), build scripts (`Makefile`, `build.ps1`), technical report (`docs/TECHNICAL_REPORT.md`), and two-part video demo script (`docs/VIDEO_DEMO_SCRIPT.md`).
- **Part B & Integration (ChatGPT):** Implementing `crossover` (OX/PMX), `mutation` (swap/inversion), `replacement` (elitism and odd populations), `logging` (CSV export), `ga_solver` (GA and random-search baseline), `batch_experiments`, unified CLI (`src/main.c`), the 15-case Part B/integration test suite (`tests/test_part_b.c`), and the Python analysis/plotting script (`scripts/analyze_experiments.py`).

## Verification & Corrections Performed
- **Strict compilation on both platforms:** Compiled all four targets with `-std=c11 -Wall -Wextra -Wpedantic -Werror -Wshadow -O2` and zero warnings on both **Linux GCC 14.2.0** and **Windows MinGW-W64 GCC 16.2.0**. A missing `<stddef.h>` include in `src/rng.c` found during Linux testing was fixed in PR #1 (`51b821d`).
- **Hand-calculated checks & operator verification:** Verified conflict counts by hand (`[1, 3, 0, 2]` → `0`, `[0, 1, 2, 3]` → `6`, `[0, 1, 3, 2]` → `2`, `[1, 3, 2, 0]` → `1`) and exact worked OX/PMX examples (`B03`).
- **Independent validator & invariant testing:** Verified that `validator` rejects forged `Individual.conflicts` metadata (`TC-07`). Stress-tested 4,000 initial permutations (`TC-12`), 6,000 OX + 6,000 PMX children (`B01–B02`), and 2,000 swap + 2,000 inversion mutations (`B05`).
- **Statistical & sanitizer verification:** Confirmed linear ranking probabilities match Baker's formula over 50,000 draws (`max_err = 0.0034`, `TC-17`). Ran Part B tests under GCC AddressSanitizer and UndefinedBehaviorSanitizer on Linux (passed).
- **Real experimental data audit:** Executed the 200-run batch (`A, B, C, D + Random`, `N = 4, 8, 16, 32`, 10 seeds each) and independently validated all 200 run records and 45,822 progress records via Python (`scripts/analyze_experiments.py`). Re-ran the batch with the same seed and verified identical non-timing outputs. No experimental outcomes were fabricated.
- **CLI smoke testing:** Verified interactive `nqueens_part_a.exe` (including a wording fix in option 5 so permutation-only output does not claim zero diagonal conflicts) and `nqueens.exe` (`ga`, `random`, `batch`, `N = 1`, `N = 2`, honest failure reporting) on Windows.

Both students remain responsible for understanding, explaining, and modifying the submitted code and experimental findings during individual assessment.
