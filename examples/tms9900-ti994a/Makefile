EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
TI994A_DIR := $(EXAMPLE_DIR)../../src/rt/ti994a
TI994A_LIBS := $(TI994A_DIR)/ti994a.lib $(TI994A_DIR)/ti994a_font.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --target=tms9900 --format=coff --dump-ir --dump-asm --out="$@" "$<"

# The libraries are src/rt/ti994a/'s own build products, built here via a sub-make.
$(TI994A_LIBS):
	$(MAKE) -C $(TI994A_DIR)

# --format=raw only: no TI-99/4A cartridge or disk container format is implemented.
$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(TI994A_LIBS)
	$(RCC) --debug-map --link --target=tms9900 --format=raw --out="$@" "$(BUILD_DIR)/main.o" $(TI994A_LIBS)

# Runs the image on tests/tms9900_sim.py's TI-99/4A model and checks the greeting reached the
# VDP name table.
test: $(BUILD_DIR)/main.raw
	python3 $(EXAMPLE_DIR)test.py "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
