EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
SORDM5_DIR := $(EXAMPLE_DIR)../../src/rt/sordm5
SORDM5_LIB := $(SORDM5_DIR)/sordm5.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --target=z80-sordm5 --format=coff --dump-ir --dump-asm --out="$@" "$<"

# sordm5.lib is src/rt/sordm5/'s own build product (see that directory's own Makefile) - built
# here via a sub-make rather than recompiling sordm5.c a second time.
$(SORDM5_LIB):
	$(MAKE) -C $(SORDM5_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(SORDM5_LIB)
	$(RCC) --debug-map --link --target=z80-sordm5 --format=raw --out="$@" "$(BUILD_DIR)/main.o" "$(SORDM5_LIB)"

# Runs main.raw on a real Z80 core (test.py) - see that script's own header comment.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
