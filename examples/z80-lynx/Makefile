EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
LYNX_DIR := $(EXAMPLE_DIR)../../src/rt/lynx
LYNX_LIB := $(LYNX_DIR)/lynx.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --target=z80-lynx --format=coff --dump-ir --dump-asm --out="$@" "$<"

# lynx.lib is src/rt/lynx/'s own build product (see that directory's own Makefile) - built here
# via a sub-make rather than recompiling lynx.c a second time.
$(LYNX_LIB):
	$(MAKE) -C $(LYNX_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(LYNX_LIB)
	$(RCC) --debug-map --link --target=z80-lynx --format=raw --out="$@" "$(BUILD_DIR)/main.o" "$(LYNX_LIB)"

# Runs main.raw on a real Z80 core (test.py) - see that script's own header comment.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
