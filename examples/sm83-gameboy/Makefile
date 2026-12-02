EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
GAMEBOY_DIR := $(EXAMPLE_DIR)../../src/rt/gameboy
GAMEBOY_LIBS := $(GAMEBOY_DIR)/gameboy.lib $(GAMEBOY_DIR)/gameboy_lcd.lib $(GAMEBOY_DIR)/gameboy_timer.lib $(GAMEBOY_DIR)/gameboy_sound.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.gb

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=sm83-gameboy-coff --dump-ir --dump-asm --out="$@" "$<"

# gameboy*.lib are src/rt/gameboy/'s own build products (see that directory's own Makefile) -
# built here via a sub-make rather than recompiling the runtime a second time, the same pattern
# examples/6809-vectrex/Makefile uses for vectrex.lib.
$(GAMEBOY_LIBS):
	$(MAKE) -C $(GAMEBOY_DIR)

# The real Game Boy cartridge ROM image - see ../../src/fileformat/gameboyrom/GameboyRomFormat.h.
$(BUILD_DIR)/main.gb: $(BUILD_DIR)/main.o $(GAMEBOY_LIBS)
	$(RCC) --debug-map --link --platform=sm83-gameboy-gbrom --out="$@" "$(BUILD_DIR)/main.o" $(GAMEBOY_LIBS)

# Runs the cartridge on PyBoy (see test.py) and checks the result. If PyBoy isn't installed,
# falls back to checking the ROM was produced at all - see test.py's own header comment.
test: all
	python3 test.py "$(BUILD_DIR)/main.gb"

clean:
	rm -rf "$(BUILD_DIR)"
