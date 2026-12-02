EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
H89_DIR := $(EXAMPLE_DIR)../../src/rt/h89
H89_LIB := $(H89_DIR)/h89.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=z80-raw --dump-ir --dump-asm --out="$@" "$<"

# h89.lib is src/rt/h89/'s own build product (see that directory's own
# Makefile) - built here via a sub-make rather than recompiling h89.c a
# second time, so this example links the same object every other h89.c
# consumer would.
$(H89_LIB):
	$(MAKE) -C $(H89_DIR)

# --base='$100': CP/M's TPA, where HDOS's and CP/M's own program loaders both deposit a user
# program on a real H89 - the same convention src/rt/altair/'s own example uses for the Altair.
$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(H89_LIB)
	$(RCC) --debug-map --link --platform=z80-raw --base='$$100' --out="$@" "$(BUILD_DIR)/main.o" "$(H89_LIB)"

# Runs main.raw on a real, independent Z80 core (test.py) - see that
# script's own header comment.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
