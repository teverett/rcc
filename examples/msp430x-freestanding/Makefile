EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.bin

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=msp430x-raw --dump-ir --dump-asm --out="$@" "$<"

$(BUILD_DIR)/main.bin: $(BUILD_DIR)/main.o
	$(RCC) --debug-map --link --platform=msp430x-raw --out="$@" "$<"

# No verified MSP430/MSP430X emulator is wired into this project (see docs/known-bugs.md) -
# `test` only confirms the build output exists, the same convention
# ../cortex-m33-rp2350/ uses for a target with no simulator wired in.
test: all
	test -s "$(BUILD_DIR)/main.bin"

clean:
	rm -rf "$(BUILD_DIR)"
