EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.dsk

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --target=z80 --format=coff --out="$@" "$<"

# --base=0x4400: the boot sector (src/bootloader/trs80/Trs80BootSector.cpp) always loads a
# Model III disk's own boot sector at $4300 (the real ROM's own fixed convention), and that code
# is still running while it copies the program in, so the program itself has to start right
# after it, at $4300 + 256 bytes = $4400 - not a choice this Makefile makes either.
$(BUILD_DIR)/main.dsk: $(BUILD_DIR)/main.o
	$(RCC) --link --target=z80 --format=trs80m3boot --base=0x4400 --out="$@" "$(BUILD_DIR)/main.o"

# No TRS-80 emulator exists anywhere in this project (examples/z80-trs80's own README notes the
# same gap for its CMD-file example), so CI can only check the disk image's own bytes, not
# actually boot it - see test.py's own header comment for exactly what it checks, and this
# directory's README for how to boot main.dsk for real in an emulator.
test: $(BUILD_DIR)/main.dsk
	python3 "test.py" "$(BUILD_DIR)/main.dsk"

clean:
	rm -rf "$(BUILD_DIR)"
