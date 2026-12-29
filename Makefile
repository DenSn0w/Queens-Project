CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -Wshadow -O2 -Iinclude
LDFLAGS := -lm

BUILD_DIR := build

PART_A_SRCS := \
	src/rng.c \
	src/representation.c \
	src/initialization.c \
	src/fitness.c \
	src/selection.c \
	src/validator.c

PART_B_SRCS := src/crossover.c src/mutation.c src/replacement.c src/logging.c src/ga_solver.c src/batch_experiments.c
FULL_SRCS := $(PART_A_SRCS) $(PART_B_SRCS)
HEADERS := $(wildcard include/*.h)
GA_BIN := $(BUILD_DIR)/nqueens
TEST_B_BIN := $(BUILD_DIR)/test_part_b

DEMO_BIN := $(BUILD_DIR)/nqueens_part_a
TEST_BIN := $(BUILD_DIR)/test_part_a

ifeq ($(OS),Windows_NT)
	GA_BIN := $(GA_BIN).exe
	TEST_B_BIN := $(TEST_B_BIN).exe
	DEMO_BIN := $(DEMO_BIN).exe
	TEST_BIN := $(TEST_BIN).exe
endif

.PHONY: all demo ga test run-test clean

all: demo ga test

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

demo: $(DEMO_BIN)

$(DEMO_BIN): $(PART_A_SRCS) src/main_part_a.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PART_A_SRCS) src/main_part_a.c -o $@ $(LDFLAGS)

ga: $(GA_BIN)

$(GA_BIN): $(FULL_SRCS) src/main.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(FULL_SRCS) src/main.c -o $@ $(LDFLAGS)

test: $(TEST_BIN) $(TEST_B_BIN)

$(TEST_B_BIN): $(FULL_SRCS) tests/test_part_b.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(FULL_SRCS) tests/test_part_b.c -o $@ $(LDFLAGS)

$(TEST_BIN): $(PART_A_SRCS) tests/test_part_a.c $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PART_A_SRCS) tests/test_part_a.c -o $@ $(LDFLAGS)

run-test: test
	./$(TEST_BIN)
	./$(TEST_B_BIN)

clean:
	rm -rf $(BUILD_DIR)
