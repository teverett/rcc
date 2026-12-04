EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
IPX_DIR := $(EXAMPLE_DIR)../../src/rt/ipx
IPX_LIB := $(IPX_DIR)/ipx.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --target=sparc --format=coff --dump-ir --dump-asm --out="$@" "$<"

# ipx.lib is src/rt/ipx/'s own build product (see that directory's Makefile) - built here via
# a sub-make rather than recompiling ipx.c a second time, so this example links the same
# object every other ipx.c consumer would.
$(IPX_LIB):
	$(MAKE) -C $(IPX_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(IPX_LIB)
	$(RCC) --debug-map --link --target=sparc --format=raw --out="$@" "$(BUILD_DIR)/main.o" "$(IPX_LIB)"

# Runs main.raw under qemu-system-sparc (test.py) - see that script's own
# header comment. Needs qemu-system-sparc on PATH.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
