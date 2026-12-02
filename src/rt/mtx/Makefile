# Builds mtx.c into mtx.lib - see src/rt/trs80/Makefile's own header comment for what ".lib"
# means here (an ordinary --format=coff object, just named by convention - rcc has no archive
# format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := mtx.lib

$(TARGET): mtx.c mtx.h
	$(RCC) --target=z80-mtx --format=coff --out=$(TARGET) mtx.c

.PHONY: clean
clean:
	rm -f $(TARGET)
