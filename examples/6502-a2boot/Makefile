EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.a2boot

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=6502-a2boot --dump-ir --dump-asm --out="$@" "$<"

# --base=$2000: the boot sector (src/bootloader/apple2/Apple2BootSector.cpp) loads this program
# straight off track 0 into RAM and jumps to it, so this address is both the disk's own load
# address and main()'s real entry point - unlike 6502-dos33/6502-prodos's own --base=$2000, which
# only matters because ProDOS's loader always enters a `SYS` file there. $2000 still clears the
# Apple ]['s own text page 1 ($0400-$07FF) that COUT writes through, same reasoning as those
# examples. No src/rt/apple2/apple2.lib here: that whole object is bigger than the boot sector's
# 3,840-byte track-0-only budget (see Apple2BootDisk.h), so main.c calls COUT directly instead -
# see its own header comment.
$(BUILD_DIR)/main.a2boot: $(BUILD_DIR)/main.o
	$(RCC) --debug-map --link --platform=6502-a2boot --base='$$2000' --out="$@" "$(BUILD_DIR)/main.o"

# No Disk II controller model exists anywhere in this project (tests/apple2_sim.py explicitly
# doesn't implement $C0E0-$C0EF), so CI can only check the disk image's own bytes, not actually
# boot it - see test.py's own header comment for exactly what it checks, and this directory's
# README for how to boot main.a2boot for real in an emulator.
test: $(BUILD_DIR)/main.a2boot
	python3 "test.py" "$(BUILD_DIR)/main.a2boot"

clean:
	rm -rf "$(BUILD_DIR)"
