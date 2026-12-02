EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
MTX_DIR := $(EXAMPLE_DIR)../../src/rt/mtx
MTX_LIB := $(MTX_DIR)/mtx.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --target=z80-mtx --format=coff --dump-ir --dump-asm --out="$@" "$<"

# mtx.lib is src/rt/mtx/'s own build product (see that directory's own Makefile) - built here
# via a sub-make rather than recompiling mtx.c a second time.
$(MTX_LIB):
	$(MAKE) -C $(MTX_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(MTX_LIB)
	$(RCC) --debug-map --link --target=z80-mtx --format=raw --out="$@" "$(BUILD_DIR)/main.o" "$(MTX_LIB)"

# Runs main.raw on a real Z80 core (test.py) - see that script's own header comment.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
