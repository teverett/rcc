# Builds ace.c into ace.lib - see src/rt/trs80/Makefile's own header
# comment for what ".lib" means here (an ordinary --format=coff object,
# just named by convention - rcc has no archive format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := ace.lib

$(TARGET): ace.c ace.h
	$(RCC) --target=z80 --format=coff --out=$(TARGET) ace.c

.PHONY: clean
clean:
	rm -f $(TARGET)
