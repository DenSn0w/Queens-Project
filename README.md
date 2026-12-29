# CS3005 Project 3: N-Queens Genetic Algorithm Solver

Integrated C11 implementation of Student A and Student B modules for CS3005 Project 3 (*N-Queens Genetic Algorithm Solver and Experimental Analysis Platform in C*):
- Shared data model and API contract (`ga_types.h`, `student_b_api.h`)
- Deterministic portable PRNG (`rng.h` / `rng.c`)
- Representation, lifecycle, deep copy, config validation, and console display (`representation.h` / `representation.c`)
- Permutation initialization via Fisher–Yates shuffle (`initialization.h` / `initialization.c`)
- Diagonal conflict evaluation, evaluation budget control, and population statistics (`fitness.h` / `fitness.c`)
- Parent selection: **Tournament** and **Rank-based (linear ranking)** (`selection.h` / `selection.c`)
- Independent final-solution validator (`validator.h` / `validator.c`)
- Standalone interactive console demo (`main_part_a.c`)
- Automated unit & invariant test suite (`tests/test_part_a.c`, 18 test cases)

## Full solver (Part B integration)

The original Part A demo and tests remain available. The separate `nqueens`
program runs configurable GA searches, a random search baseline, and
reproducible batches.

### Quick start

Linux / macOS / MSYS2:
```bash
make all
make run-test
./build/nqueens ga --n 8 --seed 42 --log progress.csv
./build/nqueens ga --n 16 --selection rank --crossover pmx --mutation inversion --pm 0.2 --budget 50000 --log rank.csv
./build/nqueens random --n 8 --budget 20000 --seed 42
./build/nqueens batch --sizes 4,8,16,32 --budgets 10000,20000,50000,100000 --repetitions 10 --configs A,B,C,D --seed 42 --output experiments/results.csv
```

Windows PowerShell (GCC required; from the project folder):
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
.\build\nqueens.exe --help
.\build\nqueens.exe ga --n 8 --seed 42 --log progress.csv
.\build\nqueens.exe batch --output experiments/results.csv
```

Run `nqueens --help` for every option. Batch configurations A/B/C/D use
tournament/rank/tournament/tournament selection and swap mutation at
0.10/0.10/0.05/0.20 by default. All other settings and per-board budgets
are identical across configurations. For selected configurations the CSV
configuration IDs follow the order given in `--configs`.
The default batch writes both run-level results and a companion progress CSV.
CSV files are generated outputs; the supplied experiment snapshot is included.

Part B files:
- `src/crossover.c`, `src/mutation.c`, `src/replacement.c`, `src/logging.c`
- `src/ga_solver.c`, `src/batch_experiments.c`, `src/main.c`
- `include/part_b_internal.h` (internal shared evaluation-stop helper)
- `tests/test_part_b.c` (15 additional test groups)
- `docs/PART_B.md`, `docs/TEST_REPORT_PART_B.md`, `docs/EXPERIMENT_ANALYSIS.md`
- `docs/TECHNICAL_REPORT.md` (full technical report)
- `docs/VIDEO_DEMO_SCRIPT.md` (two-part separate recording script for 15–20 min demo)
- `experiments/` (actual run data, summary and charts)
- `scripts/analyze_experiments.py` (optional Python + matplotlib analysis)

## Original Part A project structure

```text
project/
├── include/
│   ├── ga_types.h          # Core structs, enums, constants (shared contract)
│   ├── rng.h               # Deterministic 64-bit PRNG (SplitMix64 + xorshift64*)
│   ├── representation.h    # Lifecycle, deep copy, config validation, board printing
│   ├── initialization.h    # Fisher-Yates permutation initialization
│   ├── fitness.h           # Diagonal conflict count, eval counter, population stats
│   ├── selection.h         # Tournament & linear rank-based selection
│   ├── validator.h         # Independent permutation & solution validator
│   └── student_b_api.h     # Agreed API header for Student B's modules
├── src/
│   ├── rng.c
│   ├── representation.c
│   ├── initialization.c
│   ├── fitness.c
│   ├── selection.c
│   ├── validator.c
│   └── main_part_a.c       # Interactive Part A console demo
├── tests/
│   └── test_part_a.c       # 18 automated test cases (TC-01 .. TC-18)
├── docs/
│   ├── INTEGRATION_GUIDE.md   # How Student B plugs in their modules
│   ├── TEST_REPORT_PART_A.md  # Full documented test report
│   ├── CONTRIBUTION_TABLE.md  # Contribution tracking table
│   └── AI_USE_STATEMENT.md    # AI-use statement
├── Makefile
├── build.ps1
└── README.md
```

## Key Design Decisions

### 1. Permutation Representation
`genes[col] = row`, with each integer in `0..N-1` appearing exactly once.
This guarantees one queen per column and one queen per row by construction, leaving only diagonal conflicts to be minimized.

- Supported range: `N = 1..256` (`NQUEENS_MIN_BOARD_SIZE..NQUEENS_MAX_BOARD_SIZE`)
- `N = 1`: Trivial solution `[0]` with `0` conflicts
- `N = 2, 3`: Mathematically no solution exists (`STATUS_ERR_NO_SOLUTION`)
- `N <= 0` or `N > 256`: Invalid (`STATUS_ERR_INVALID_BOARD_SIZE`)

### 2. Conflict Calculation
Lower is better; `0` indicates a valid solution when the chromosome is a valid permutation. Each conflicting pair is counted once (`i < j`):

$$c(\text{board}) = \sum_{0 \le i < j < N} \mathbf{1}\bigl[|\text{board}[i] - \text{board}[j]| = j - i\bigr]$$

### 3. Parent Selection Methods
- **Tournament Selection**: Draws `k = tournament_size` candidates uniformly at random (with replacement) and returns the one with the fewest conflicts. Lower-conflict candidates win more often, while weaker candidates can still win when drawn together.
- **Rank-Based Selection (Linear Ranking, Baker 1985)**: Sorts individuals from worst (rank $r = 0$, highest conflicts) to best (rank $r = P - 1$, lowest conflicts). Raw conflict counts are **never** used as roulette weights. With selection pressure $s \in [1.0, 2.0]$:

$$p(r) = \frac{2 - s}{P} + \frac{2r(s - 1)}{P(P - 1)}, \qquad \sum_{r=0}^{P-1} p(r) = 1$$

## Build & Run

### Windows (PowerShell)
```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

This builds the original demo and tests plus the integrated solver and Part B tests using strict C11 flags (`-std=c11 -Wall -Wextra -Wpedantic -Werror -Wshadow -O2`).

To launch the interactive console demo:
```powershell
.\build\nqueens_part_a.exe
```

### Linux / macOS / MSYS2 (`make`)
```bash
make all
make run-test
./build/nqueens_part_a
```

## Example Interactive Menu Options (`nqueens_part_a`)
1. Configure parameters & validate (try `N = 2`, `N = 1`, `N = 8`, odd pop sizes, invalid values)
2. Initialize & evaluate population (displays stats and best board)
3. Inspect individual by index (prints chromosome, board, fitness, and independent validation)
4. Run parent selection demo (Tournament or Rank-based draw statistics)
5. Validate a custom chromosome (e.g., enter `N = 4` and `1 3 0 2`)
6. Verify seed reproducibility (compares two populations generated from the same seed)
0. Exit cleanly (releases all dynamically allocated memory)
