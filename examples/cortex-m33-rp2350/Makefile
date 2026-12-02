EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
RP2350_DIR := $(EXAMPLE_DIR)../../src/rt/rp2350
RP2350_LIB := $(RP2350_DIR)/rp2350.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw $(BUILD_DIR)/main.uf2

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=cortex-m33-raw --dump-ir --dump-asm --out="$@" "$<"

# rp2350.lib is src/rt/rp2350/'s own build product (see that directory's own Makefile) - built
# here via a sub-make rather than recompiling rp2350.c a second time, so this example links the
# same object every other rp2350.c consumer would.
$(RP2350_LIB):
	$(MAKE) -C $(RP2350_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(RP2350_LIB)
	$(RCC) --debug-map --link --platform=cortex-m33-raw --base=0x10000000 --out="$@" "$(BUILD_DIR)/main.o" "$(RP2350_LIB)"

# The real RP2350 BOOTSEL-drive image (github.com/microsoft/uf2) - see
# ../../src/fileformat/uf2/Uf2Format.h. Copying this onto a Pico 2 held in BOOTSEL mode flashes
# and runs it on real hardware.
$(BUILD_DIR)/main.uf2: $(BUILD_DIR)/main.o $(RP2350_LIB)
	$(RCC) --link --platform=cortex-m33-uf2 --base=0x10000000 --out="$@" "$(BUILD_DIR)/main.o" "$(RP2350_LIB)"

# No verified RP2350 emulator (QEMU, Renode, or otherwise) is available to this project (see
# docs/known-bugs.md) - `test` only confirms the build output exists, the same convention
# ../tms9900-ti994a/ uses for a target with no simulator wired in.
test: all
	test -s "$(BUILD_DIR)/main.raw"
	test -s "$(BUILD_DIR)/main.uf2"

clean:
	rm -rf "$(BUILD_DIR)"
