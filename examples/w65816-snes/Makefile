EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
SNES_DIR := $(EXAMPLE_DIR)../../src/rt/snes
SNES_LIB := $(SNES_DIR)/snes.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.sfc

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=w65816-raw --dump-ir --dump-asm --out="$@" "$<"

# snes.lib is src/rt/snes/'s own build product (see that directory's own Makefile) - built here
# via a sub-make rather than recompiling snes.c a second time, so this example links the same
# object every other snes.c consumer would.
$(SNES_LIB):
	$(MAKE) -C $(SNES_DIR)

$(BUILD_DIR)/main.sfc: $(BUILD_DIR)/main.o $(SNES_LIB)
	$(RCC) --link --platform=w65816-snesrom --out="$@" "$(BUILD_DIR)/main.o" "$(SNES_LIB)"

# A flat binary too, same bytes minus the LoROM header/vector table - useful for a disassembler
# or a future simulator that wants to load raw bytes at a fixed address without first stripping
# the header back off.
$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(SNES_LIB)
	$(RCC) --link --platform=w65816-raw --out="$@" "$(BUILD_DIR)/main.o" "$(SNES_LIB)"

# No SNES emulator runs headlessly in this project's CI/dev environment (checked: snes9x is a
# GUI-only macOS app with no scriptable/CLI mode; no `pip3`-installable SNES core exists the way
# py65 covers the 6502/65C02 targets here) - see docs/known-bugs.md. `test` only confirms the
# build pipeline produces a well-formed ROM image (right size, valid checksum - the same
# structural check SnesRomFormatReader itself performs) and leaves execution unverified.
test: all $(BUILD_DIR)/main.raw
	python3 test.py "$(BUILD_DIR)/main.sfc"

clean:
	rm -rf "$(BUILD_DIR)"
