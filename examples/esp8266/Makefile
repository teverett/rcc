EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
ESP8266_DIR := $(EXAMPLE_DIR)../../src/rt/esp8266
ESP8266_LIB := $(ESP8266_DIR)/esp8266.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.img

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=esp8266-coff --dump-ir --dump-asm --out="$@" "$<"

# esp8266.lib is src/rt/esp8266/'s own build product (see that directory's own Makefile) -
# built here via a sub-make rather than recompiling esp8266.c a second time.
$(ESP8266_LIB):
	$(MAKE) -C $(ESP8266_DIR)

$(BUILD_DIR)/main.img: $(BUILD_DIR)/main.o $(ESP8266_LIB)
	$(RCC) --debug-map --link --platform=esp8266-esp8266img --out="$@" "$(BUILD_DIR)/main.o" "$(ESP8266_LIB)"

# No usable ESP8266/Xtensa-LX106 emulator is wired into this project (QEMU's own `xtensa`
# target only ships the windowed dc232b/de212 configs, not this core's own non-windowed dc233c/
# lx106 one - see docs/known-bugs.md), so this only confirms the compile-then-link pipeline
# succeeds and produces a non-empty image - execution is unverified.
test: all
	test -s "$(BUILD_DIR)/main.img"

clean:
	rm -rf "$(BUILD_DIR)"
