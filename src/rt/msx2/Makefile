# Builds msx2.c into msx2.lib - see src/rt/trs80/Makefile's own header comment for what ".lib"
# means here (an ordinary --format=coff object, just named by convention - rcc has no archive
# format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := msx2.lib

$(TARGET): msx2.c msx2.h
	$(RCC) --target=z80-msx2 --format=coff --out=$(TARGET) msx2.c

.PHONY: clean
clean:
	rm -f $(TARGET)
