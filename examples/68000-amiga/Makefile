EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
AMIGA_DIR := $(EXAMPLE_DIR)../../src/rt/amiga
AMIGA_LIB := $(AMIGA_DIR)/amiga.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.hunk

$(BUILD_DIR):
	mkdir -p "$@"

# `hunk` is link-output-only (see ../../src/fileformat/amigahunk/AmigaHunkFormat.h's own header
# comment), so there's no `--platform=68000-amiga-hunk` single-step compile the way
# `--platform=6809-raw` works for 6809-coco's own main.o - this compiles to a relocatable
# object first instead, exactly like a real two-file Amiga build would.
$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --target=68000-amiga --format=coff -I$(AMIGA_DIR) --dump-ir --out="$@" "$<"

# amiga.lib is src/rt/amiga/'s own build product (see that directory's own Makefile) - built
# here via a sub-make rather than recompiling amiga.c a second time.
$(AMIGA_LIB):
	$(MAKE) -C $(AMIGA_DIR)

$(BUILD_DIR)/main.hunk: $(BUILD_DIR)/main.o $(AMIGA_LIB)
	$(RCC) --link --target=68000-amiga --format=hunk --out="$@" "$(BUILD_DIR)/main.o" "$(AMIGA_LIB)"

# No usable Amiga emulator is wired into this project (see docs/known-bugs.md): QEMU has no
# Amiga machine model, and a real one (FS-UAE/WinUAE) needs a Kickstart ROM image this project
# can't distribute or install in CI. This only confirms the compile-then-link pipeline succeeds
# and produces a non-empty AmigaOS executable - execution is unverified.
test: all
	test -s "$(BUILD_DIR)/main.hunk"

clean:
	rm -rf "$(BUILD_DIR)"
