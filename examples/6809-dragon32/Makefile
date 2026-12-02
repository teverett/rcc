EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
DRAGON32_DIR := $(EXAMPLE_DIR)../../src/rt/dragon32
DRAGON32_LIB := $(DRAGON32_DIR)/dragon32.lib
DRAGON32_ALL := $(DRAGON32_LIB) $(DRAGON32_DIR)/dragon32_input.lib $(DRAGON32_DIR)/dragon32_sound.lib \
	$(DRAGON32_DIR)/dragon32_video.lib $(DRAGON32_DIR)/dragon32_io.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw $(BUILD_DIR)/main.decb $(BUILD_DIR)/api_test.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=6809-raw --dump-ir --dump-asm --out="$@" "$<"

$(BUILD_DIR)/api_test.o: api_test.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=6809-raw --dump-ir --dump-asm --out="$@" "$<"

# The library objects are src/rt/dragon32/'s own build products (see that directory's
# Makefile), built here via a sub-make rather than recompiled a second time.
$(DRAGON32_ALL):
	$(MAKE) -C $(DRAGON32_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(DRAGON32_LIB)
	$(RCC) --debug-map --link --platform=6809-raw --out="$@" "$(BUILD_DIR)/main.o" "$(DRAGON32_LIB)"

# The Disk Extended Color BASIC binary layout - see ../../src/fileformat/decb/DecbFormat.h and
# README.md for where it loads.
$(BUILD_DIR)/main.decb: $(BUILD_DIR)/main.o $(DRAGON32_LIB)
	$(RCC) --link --platform=6809-decb --out="$@" "$(BUILD_DIR)/main.o" "$(DRAGON32_LIB)"

# Links api_test.c, which calls every dragon32.h function, against all five library objects.
$(BUILD_DIR)/api_test.raw: $(BUILD_DIR)/api_test.o $(DRAGON32_ALL)
	$(RCC) --link --platform=6809-raw --out="$@" "$(BUILD_DIR)/api_test.o" $(DRAGON32_ALL)

# Runs main.raw on tests/dragon32_sim.py (test.py) and confirms the other outputs exist.
test: all
	python3 test.py "$(BUILD_DIR)/main.raw"
	test -s "$(BUILD_DIR)/main.decb"
	test -s "$(BUILD_DIR)/api_test.raw"

clean:
	rm -rf "$(BUILD_DIR)"
