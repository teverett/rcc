EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
KAYPRO_DIR := $(EXAMPLE_DIR)../../src/rt/kaypro
KAYPRO_LIB := $(KAYPRO_DIR)/kaypro.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.com

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=z80-kaypro-raw --dump-ir --dump-asm --out="$@" "$<"

# kaypro.lib is src/rt/kaypro/'s own build product (see that directory's own Makefile) -
# built here via a sub-make rather than recompiling kaypro.c a second time, so this example
# links the same object every other kaypro.c consumer would.
$(KAYPRO_LIB):
	$(MAKE) -C $(KAYPRO_DIR)

# `.com` is exactly `--format=raw`'s own output (a CP/M `.com` program has no header at all -
# see Z80LinkerFactory.cpp's makeZ80KayproLinker()), just named the way a real CP/M disk would
# carry it.
$(BUILD_DIR)/main.com: $(BUILD_DIR)/main.o $(KAYPRO_LIB)
	$(RCC) --debug-map --link --platform=z80-kaypro-raw --out="$@" "$(BUILD_DIR)/main.o" "$(KAYPRO_LIB)"

# Runs main.com on a real Z80 core (test.py) - see that script's own header comment.
test: $(BUILD_DIR)/main.com
	python3 "test.py" "$(BUILD_DIR)/main.com"

clean:
	rm -rf "$(BUILD_DIR)"
