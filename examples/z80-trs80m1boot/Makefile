EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.dsk

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --target=z80 --format=coff --out="$@" "$<"

# --base=0x4300: the boot sector (src/bootloader/trs80/Trs80BootSector.cpp) always loads a
# Model I disk's own boot sector at $4200 and the program it reads right after it, at $4300 -
# the real ROM's own fixed convention on both models (see that file's own header comment), not
# a choice this Makefile makes.
$(BUILD_DIR)/main.dsk: $(BUILD_DIR)/main.o
	$(RCC) --link --target=z80 --format=trs80m1boot --base=0x4300 --out="$@" "$(BUILD_DIR)/main.o"

# No TRS-80 emulator exists anywhere in this project (examples/z80-trs80's own README notes the
# same gap for its CMD-file example), so CI can only check the disk image's own bytes, not
# actually boot it - see test.py's own header comment for exactly what it checks, and this
# directory's README for how to boot main.dsk for real in an emulator.
test: $(BUILD_DIR)/main.dsk
	python3 "test.py" "$(BUILD_DIR)/main.dsk"

clean:
	rm -rf "$(BUILD_DIR)"
