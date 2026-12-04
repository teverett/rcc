EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.bin

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=ns32k-raw --dump-ir --dump-asm --out="$@" "$<"

$(BUILD_DIR)/main.bin: $(BUILD_DIR)/main.o
	$(RCC) --debug-map --link --platform=ns32k-raw --out="$@" "$<"

# No verified NS32000 emulator is wired into this project (see docs/known-bugs.md), so this only
# confirms the compile-then-link pipeline succeeds and produces a non-empty image whose first
# instruction is the entry sequence's `lprd sp, $0x100000` - execution is unverified.
test: all
	test -s "$(BUILD_DIR)/main.bin"
	test "$$(od -An -tx1 -N6 "$(BUILD_DIR)/main.bin" | tr -d ' \n')" = "efa400100000"

clean:
	rm -rf "$(BUILD_DIR)"
