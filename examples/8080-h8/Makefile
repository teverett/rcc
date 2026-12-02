EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
H8_DIR := $(EXAMPLE_DIR)../../src/rt/h8
H8_LIB := $(H8_DIR)/h8.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.raw

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=8080-raw --dump-ir --dump-asm --out="$@" "$<"

# h8.lib is src/rt/h8/'s own build product (see that directory's own
# Makefile) - built here via a sub-make rather than recompiling h8.c a
# second time, so this example links the same object every other h8.c
# consumer would.
$(H8_LIB):
	$(MAKE) -C $(H8_DIR)

$(BUILD_DIR)/main.raw: $(BUILD_DIR)/main.o $(H8_LIB)
	$(RCC) --debug-map --link --platform=8080-raw --out="$@" "$(BUILD_DIR)/main.o" "$(H8_LIB)"

# Runs main.raw on a real, independent 8080-compatible core (test.py) - see
# that script's own header comment.
test: $(BUILD_DIR)/main.raw
	python3 "test.py" "$(BUILD_DIR)/main.raw"

clean:
	rm -rf "$(BUILD_DIR)"
