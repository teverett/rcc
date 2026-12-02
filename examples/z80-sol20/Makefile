EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
SOL20_DIR := $(EXAMPLE_DIR)../../src/rt/sol20
SOL20_LIB := $(SOL20_DIR)/sol20.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=z80-raw --dump-ir --dump-asm --out="$@" "$<"

# sol20.lib is src/rt/sol20/'s own build product (see that directory's own
# Makefile) - built here via a sub-make rather than recompiling sol20.c a
# second time, so this example links the same object every other sol20.c
# consumer would.
$(SOL20_LIB):
	$(MAKE) -C $(SOL20_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(SOL20_LIB)
	$(RCC) --debug-map --link --platform=z80-raw --out="$@" "$(BUILD_DIR)/main.o" "$(SOL20_LIB)"

# Runs main.raw on a real, independent Z80 core (test.py) - see that
# script's own header comment.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
