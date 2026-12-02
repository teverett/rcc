EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
MOD80_DIR := $(EXAMPLE_DIR)../../src/rt/mod80
MOD80_LIB := $(MOD80_DIR)/mod80.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.hex

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=8080-raw --dump-ir --dump-asm --out="$@" "$<"

# mod80.lib is src/rt/mod80/'s own build product (see that directory's own
# Makefile) - built here via a sub-make rather than recompiling mod80.c a
# second time, so this example links the same object every other mod80.c
# consumer would.
$(MOD80_LIB):
	$(MAKE) -C $(MOD80_DIR)

# --platform=8080-hex is the MOD 80's own native tape-load format (see
# src/fileformat/hex/IntelHexFormat.h) - a real machine's monitor `R`(ead)
# command loads this same byte stream off paper tape.
$(BUILD_DIR)/main.hex: $(BUILD_DIR)/main.o $(MOD80_LIB)
	$(RCC) --debug-map --link --platform=8080-hex --out="$@" "$(BUILD_DIR)/main.o" "$(MOD80_LIB)"

# Runs main.hex on a real, independent 8080-compatible core (test.py) - see
# that script's own header comment.
test: $(BUILD_DIR)/main.hex
	python3 "test.py" "$(BUILD_DIR)/main.hex"

clean:
	rm -rf "$(BUILD_DIR)"
