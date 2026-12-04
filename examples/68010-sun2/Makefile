EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
SUN2_DIR := $(EXAMPLE_DIR)../../src/rt/sun2
SUN2_LIB := $(SUN2_DIR)/sun2.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=68010-sun2-raw --dump-ir --dump-asm --out="$@" "$<"

# sun2.lib is src/rt/sun2/'s own build product (see that directory's own Makefile) - built
# here via a sub-make rather than recompiling sun2.c a second time.
$(SUN2_LIB):
	$(MAKE) -C $(SUN2_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(SUN2_LIB)
	$(RCC) --debug-map --link --platform=68010-sun2-raw --out="$@" "$(BUILD_DIR)/main.o" "$(SUN2_LIB)"

# No verified Sun-2 emulator is wired into this project yet (see docs/known-bugs.md), so this
# only confirms the compile-then-link pipeline succeeds and produces a non-empty image -
# execution is unverified.
test: all
	test -s "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
