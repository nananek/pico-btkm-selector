CC ?= cc
CFLAGS ?= -O2 -g
CPPFLAGS += -Isrc -Itest
WARNINGS := -std=c11 -Wall -Wextra -Wpedantic -Werror

BUILD_DIR := build
PURE_SRCS := \
	src/buttons.c \
	src/leds.c \
	src/hid_parser.c \
	src/hid_router.c \
	src/settings.c \
	src/mode.c
TEST_SRCS := $(wildcard test/test_*.c)

.PHONY: all test clean

all: test

$(BUILD_DIR)/unit_tests: $(PURE_SRCS) $(TEST_SRCS)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) -o $@ $^

test: $(BUILD_DIR)/unit_tests
	./$(BUILD_DIR)/unit_tests

clean:
	rm -rf $(BUILD_DIR)
