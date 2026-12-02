# Builds snes.c into snes.lib - see src/rt/trs80/Makefile's own header comment for what ".lib"
# means here.
RCC      ?= ../../../build/bin/rcc
TARGET   := snes.lib

$(TARGET): snes.c snes.h
	$(RCC) --target=w65816 --format=coff --out=$(TARGET) snes.c

.PHONY: clean
clean:
	rm -f $(TARGET)
