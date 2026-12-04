# Builds lynx.c into lynx.lib - see src/rt/trs80/Makefile's own header comment for what ".lib"
# means here (an ordinary --format=coff object, just named by convention - rcc has no archive
# format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := lynx.lib

$(TARGET): lynx.c lynx.h
	$(RCC) --target=z80-lynx --format=coff --out=$(TARGET) lynx.c

.PHONY: clean
clean:
	rm -f $(TARGET)
