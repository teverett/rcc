EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
ZX81_DIR := $(EXAMPLE_DIR)../../src/rt/zx81
ZX81_LIB := $(ZX81_DIR)/zx81.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --target=z80-zx81 --format=coff --dump-ir --dump-asm --out="$@" "$<"

$(ZX81_LIB):
	$(MAKE) -C $(ZX81_DIR)

# Linked at $6000, the default load address (see README.md).
$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(ZX81_LIB)
	$(RCC) --debug-map --link --target=z80-zx81 --format=raw --out="$@" "$(BUILD_DIR)/main.o" "$(ZX81_LIB)"

test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
