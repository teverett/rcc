# Builds sol20.c into sol20.lib - see src/rt/trs80/Makefile's own header
# comment for what ".lib" means here (an ordinary --format=coff object,
# just named by convention - rcc has no archive format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := sol20.lib

$(TARGET): sol20.c sol20.h
	$(RCC) --target=z80 --format=coff --out=$(TARGET) sol20.c

.PHONY: clean
clean:
	rm -f $(TARGET)
