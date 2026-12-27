# Инструкция по интеграции со Студентом B

Этот документ описывает, как **Студент B** подключает свои модули (**crossover, mutation, replacement/elitism, logging, integrated GA solver, random-search baseline, batch experiments**) к готовой Части A.

## 1. Какие файлы уже готовы (Часть A)

| Заголовок | Реализация | Назначение |
|---|---|---|
| `include/ga_types.h` | — | Общие типы, enum'ы, константы (`Individual`, `Population`, `GAConfig`, `RunResult`, `GenerationLog`) |
| `include/rng.h` | `src/rng.c` | Детерминированный 64-битный PRNG (`rng_seed`, `rng_next_int`, `rng_range`, `rng_next_double`) |
| `include/representation.h` | `src/representation.c` | Выделение/освобождение/глубокое копирование, валидация `GAConfig`, вывод доски и `RunResult` |
| `include/initialization.h` | `src/initialization.c` | Генерация перестановок (Fisher–Yates shuffle) |
| `include/fitness.h` | `src/fitness.c` | Подсчёт диагональных конфликтов, счётчик оценок и лимит бюджета, статистика популяции |
| `include/selection.h` | `src/selection.c` | Tournament selection и Rank-based linear selection (`RankSelectionTable` для быстрого отбора за $O(\log P)$) |
| `include/validator.h` | `src/validator.c` | Независимая проверка перестановки и полного решения (игнорирует `ind->conflicts`) |
| `include/student_b_api.h` | *(реализует Студент B)* | Согласованный контракт функций Части B |

## 2. Правила владения памятью (очень важно)

1. Каждая структура `Individual` **единолично** владеет своим массивом `genes` (никакого общего указателя между родителем и потомком).
2. Для копирования особи всегда используйте `individual_copy(&dst, &src)` — она делает глубокое копирование.
3. При создании потомков в `replacement_next_generation`:
   - Всегда инициализируйте буфер следующего поколения через `population_init(&next_pop, cfg->population_size, cfg->board_size)`.
   - Не перезаписывайте `current_pop`, пока он нужен для отбора родителей и копирования элиты.
   - Для пропущенного кроссовера (`rng_next_double(rng) >= cfg->crossover_prob`) копируйте родителей через `individual_copy`.
   - После изменения хромосомы сбрасывайте `ind.is_evaluated = false; ind.conflicts = -1;`, чтобы `fitness_evaluate_population` честно пересчитала фитнес и увеличила `eval_counter`.
4. Для генерации **всех** случайных чисел используйте только `Rng *rng` из `rng.h` (не `rand()`), чтобы гарантировать воспроизводимость по `cfg->seed`.

## 3. Как эффективно использовать Rank-based Selection

Внутри одного поколения стройте таблицу **один раз**, а выбирайте родителей много раз:

```c
RankSelectionTable rank_tbl;
if (cfg->selection_method == SELECTION_RANK) {
    if (rank_table_build(&rank_tbl, current_pop, cfg->rank_selection_pressure) != STATUS_OK) {
        return STATUS_ERR_ALLOC;
    }
}

/* В цикле генерации потомков: */
int p1 = (cfg->selection_method == SELECTION_RANK)
             ? rank_table_select(&rank_tbl, rng)
             : selection_tournament(current_pop, cfg->tournament_size, rng);

/* После цикла: */
if (cfg->selection_method == SELECTION_RANK) {
    rank_table_free(&rank_tbl);
}
```

## 4. Как проверять финальное решение в `ga_run` и `random_search_run`

Перед тем как выставить `result->solution_found = true`, обязательно вызывайте независимый валидатор:

```c
int best_idx = fitness_find_best_index(&current_pop);
if (best_idx >= 0 && current_pop.individuals[best_idx].conflicts == 0) {
    ValidationStatus vs = validate_individual_solution(&current_pop.individuals[best_idx]);
    if (vs == VALID_OK) {
        result->solution_found = true;
        result->termination_reason = TERM_SOLUTION_FOUND;
    }
}
```

## 5. Особые случаи и бюджет оценок

- Сначала вызовите `config_validate(cfg, err_buf, sizeof(err_buf))`.
  - Если `board_classify_size(cfg->board_size) == BOARD_CASE_TRIVIAL` (`N = 1`), верните `[0]` с `TERM_TRIVIAL_SOLUTION` и `solution_found = true`.
  - Если `STATUS_ERR_NO_SOLUTION` (`N = 2` или `3`), верните `TERM_NO_SOLUTION` и `solution_found = false`.
- Для оценки новых особей используйте `fitness_evaluate_population(&next_pop, &eval_counter, cfg->max_evaluations, &eval_now)`: она сама остановится точно при `eval_counter == cfg->max_evaluations`.
- Для вывода результата используйте готовую функцию `run_result_print(stdout, &result)`.

## 6. Что нужно добавить в `Makefile` при объединении

Просто создайте файлы `src/crossover.c`, `src/mutation.c`, `src/replacement.c`, `src/logging.c`, `src/ga_solver.c`, `src/batch_experiments.c`, `src/main.c` и добавьте их к `PART_A_SRCS`:

```makefile
FULL_SRCS := $(PART_A_SRCS) \
	src/crossover.c \
	src/mutation.c \
	src/replacement.c \
	src/logging.c \
	src/ga_solver.c \
	src/batch_experiments.c
```

## 7. Что остаётся сделать совместно (по таблице PDF стр. 16)

- Интеграция Части A и Части B в единое консольное приложение.
- Тесты для кроссовера, мутации, элитизма, нечётных популяций, лимита оценок и `random_search_run` (дополнительно к 18 тестам Части A).
- Эксперимент из раздела 12 (конфигурации A/B/C/D + Random Search, `N = 4, 8, 16, 32`, ≥10 seed'ов).
- Итоговый технический отчёт (10–15 страниц), графики сходимости из CSV и видео-демонстрация (15–20 мин).
