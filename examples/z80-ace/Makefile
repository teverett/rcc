EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build
ACE_DIR := $(EXAMPLE_DIR)../../src/rt/ace
ACE_LIB := $(ACE_DIR)/ace.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.ace

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=z80-ace --dump-ir --dump-asm --out="$@" "$<"

# ace.lib is src/rt/ace/'s own build product (see that directory's own Makefile) - built here via
# a sub-make rather than recompiling ace.c a second time, so this example links the same object
# every other ace.c consumer would.
$(ACE_LIB):
	$(MAKE) -C $(ACE_DIR)

# --format=ace: the real Jupiter Ace cassette "bytes file" layout (see
# ../../src/fileformat/ace/AceFormat.h's own header comment), not plain --format=raw - this is
# the one z80 example whose own Makefile exercises the new native container end to end, since
# test.py below decodes it itself.
$(BUILD_DIR)/main.ace: $(BUILD_DIR)/main.o $(ACE_LIB)
	$(RCC) --debug-map --link --platform=z80-ace --out="$@" "$(BUILD_DIR)/main.o" "$(ACE_LIB)"

# Runs main.ace on a real, independent Z80 core (test.py) - see that script's own header comment.
test: $(BUILD_DIR)/main.ace
	python3 "test.py" "$(BUILD_DIR)/main.ace"

clean:
	rm -rf "$(BUILD_DIR)"
