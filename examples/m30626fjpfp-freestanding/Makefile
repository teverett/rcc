EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.bin

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=m30626fjpfp-raw --dump-ir --dump-asm --out="$@" "$<"

$(BUILD_DIR)/main.bin: $(BUILD_DIR)/main.o
	$(RCC) --debug-map --link --platform=m30626fjpfp-raw --out="$@" "$<"

# Runs main.bin on tests/m16c_sim.py (this project's M16C/60 instruction-level simulator) and
# checks main's result in R0: the sum 0+1+...+9.
test: all
	test "$$(python3 -I "$(EXAMPLE_DIR)../../tests/m16c_sim.py" "$(BUILD_DIR)/main.bin")" = 45

clean:
	rm -rf "$(BUILD_DIR)"
