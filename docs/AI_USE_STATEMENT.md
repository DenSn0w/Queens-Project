# AI-Use Statement (Part A Draft)

## Tools Used
- **Antigravity (Google DeepMind coding assistant)** — used during Student A's development phase.

## Main Purposes
- Designing the modular C11 architecture and shared header contract (`ga_types.h`, `student_b_api.h`) so Part A and Part B integrate cleanly.
- Generating initial implementations of Part A modules (`rng`, `representation`, `initialization`, `fitness`, `selection`, `validator`, `main_part_a`).
- Writing the automated unit and invariant test suite (`tests/test_part_a.c`), build scripts (`Makefile`, `build.ps1`), and draft documentation.

## Verification Performed
- All C source files and tests were compiled locally with `gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Wshadow -O2` to enforce zero compiler warnings.
- Conflict counts were cross-checked by hand on small boards (`[1, 3, 0, 2]` → 0, `[0, 1, 2, 3]` → 6, `[0, 1, 3, 2]` → 2, `[1, 3, 2, 0]` → 1).
- The independent validator was tested with forged `Individual.conflicts` values (`0` on an invalid chromosome, `99` on a valid chromosome) to ensure it inspects raw genes directly.
- Initialization invariants were stress-tested over 4,000 generated permutations across `N = 4, 8, 16, 32`.
- Linear ranking selection probabilities were empirically compared against Baker's theoretical formula over 50,000 draws.
- The interactive console application was smoke-tested with valid inputs, edge cases (`N = 2`), and malformed inputs.

*(Note: Both students remain responsible for understanding, explaining, and verifying all submitted code and experimental results during the demonstration.)*
