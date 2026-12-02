EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= $(EXAMPLE_DIR)build
INTV_DIR := $(EXAMPLE_DIR)../../src/rt/intv
INTV_LIB := $(INTV_DIR)/intv.lib

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.bin

$(BUILD_DIR):
	mkdir -p "$@"

$(BUILD_DIR)/main.o: main.c | $(BUILD_DIR)
	$(RCC) --debug-map --platform=cp1610-intv-raw --dump-ir --dump-asm --out="$@" "$<"

# intv.lib is src/rt/intv/'s own build product (see that directory's own Makefile) - built here
# via a sub-make rather than recompiling intv.c a second time, the same convention
# ../6809-coco/Makefile's own COCO_LIB uses.
$(INTV_LIB):
	$(MAKE) -C $(INTV_DIR)

# The real Intellivision cartridge ROM image - see ../../src/fileformat/intvbin/IntvBinFormat.h.
$(BUILD_DIR)/main.bin: $(BUILD_DIR)/main.o $(INTV_LIB)
	$(RCC) --debug-map --link --platform=cp1610-intv-intvbin --out="$@" "$(BUILD_DIR)/main.o" "$(INTV_LIB)"

# Runs the cartridge on tests/cp1610_sim.py's Intellivision memory map and checks main's return
# value and the words it wrote.
test: all
	python3 "$(EXAMPLE_DIR)../../tests/cp1610_sim.py" --machine=intv "$(BUILD_DIR)/main.bin" \
		--dump=0x0268:2 --dump=0x0295:1 --dump=0x02A9:1 --dump=0x3800:2 --dump=0x0000:1 --dump=0x01F8:1 \
		> "$(BUILD_DIR)/sim.out"
	printf '%s\n' 0 '0268: 0146 012E' '0295: 1804' '02A9: 366A' '3800: 00FF 0081' '0000: 0250' \
		'01F8: 003E' 'mode: color-stack display: on' | diff - "$(BUILD_DIR)/sim.out"

clean:
	rm -rf "$(BUILD_DIR)"
