EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
PCBOOT_DIR := $(EXAMPLE_DIR)../../src/rt/pcboot
PCBOOT_LIB := $(PCBOOT_DIR)/pcboot.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.img

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --target=i386-pcbios --format=coff --out="$@" "$<"

# pcboot.lib is src/rt/pcboot/'s own build product (see that directory's Makefile) - built here
# via a sub-make rather than recompiling pcboot.c a second time, same convention as
# examples/6502-dos33/'s own apple2.lib.
$(PCBOOT_LIB):
	$(MAKE) -C $(PCBOOT_DIR)

# --base=0x7e00 matches src/bootloader/i386pcbios/PcBiosBootSector.cpp's own kI386PcBiosBaseAddress
# default: the boot sector loads the rest of the program immediately after itself (0x7c00 + the
# 512-byte boot sector = 0x7e00) and jumps straight there - no relocation copy, see that file's
# own header comment.
$(BUILD_DIR)/main.img: $(BUILD_DIR)/main.o $(PCBOOT_LIB)
	$(RCC) --link --target=i386-pcbios --format=img --base=0x7e00 --out="$@" "$(BUILD_DIR)/main.o" "$(PCBOOT_LIB)"

# Same link as `raw` instead of `img` - identical bytes minus the boot sector/floppy padding
# (see src/fileformat/pcbiosboot/PcBiosBootDisk.h) - test.py reads this to confirm the entry
# stub's own `hlt` offset before setting a breakpoint on it, rather than assuming one.
$(BUILD_DIR)/main.flat: $(BUILD_DIR)/main.o $(PCBOOT_LIB)
	$(RCC) --link --target=i386-pcbios --format=raw --base=0x7e00 --out="$@" "$(BUILD_DIR)/main.o" "$(PCBOOT_LIB)"

# Boots main.img for real under qemu-system-i386's own BIOS (test.py) - the one example in this
# project that goes through actual BIOS POST and a hand-written protected-mode switch rather than
# a bare-metal loader shortcut or an existing OS/DOS. Skips gracefully if qemu isn't installed.
test: $(BUILD_DIR)/main.img $(BUILD_DIR)/main.flat
	@if command -v qemu-system-i386 >/dev/null 2>&1; then \
		python3 "test.py" "$(BUILD_DIR)/main.img" "$(BUILD_DIR)/main.flat"; \
	else \
		echo "qemu-system-i386 not found on PATH - install it (e.g. 'brew install qemu') - skipping boot test"; \
	fi

clean:
	rm -rf "$(BUILD_DIR)"
