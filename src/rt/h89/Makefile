# Builds h89.c into h89.lib, a relocatable Z80 COFF object - see
# src/rt/trs80/Makefile's own header comment for what ".lib" means here.
RCC      ?= ../../../build/bin/rcc
TARGET   := h89.lib

$(TARGET): h89.c h89.h
	$(RCC) --target=z80 --format=coff --out=$(TARGET) h89.c

.PHONY: clean
clean:
	rm -f $(TARGET)
