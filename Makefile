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

DEMO_BIN := $(BUILD_DIR)/nqueens_part_a
TEST_BIN := $(BUILD_DIR)/test_part_a

ifeq ($(OS),Windows_NT)
	DEMO_BIN := $(DEMO_BIN).exe
	TEST_BIN := $(TEST_BIN).exe
endif

.PHONY: all demo test run-test clean

all: demo test

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

demo: $(DEMO_BIN)

$(DEMO_BIN): $(PART_A_SRCS) src/main_part_a.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PART_A_SRCS) src/main_part_a.c -o $@ $(LDFLAGS)

test: $(TEST_BIN)

$(TEST_BIN): $(PART_A_SRCS) tests/test_part_a.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(PART_A_SRCS) tests/test_part_a.c -o $@ $(LDFLAGS)

run-test: test
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)
