# Builds ipx.c into ipx.lib, a relocatable sparc COFF object - see msdos/Makefile's own header
# comment for why "library" here just means --format=coff's ordinary output, named with a .lib
# extension by convention.
RCC      ?= ../../../build/bin/rcc
TARGET   := ipx.lib

$(TARGET): ipx.c ipx.h
	$(RCC) --target=sparc --format=coff --out=$(TARGET) ipx.c

.PHONY: clean
clean:
	rm -f $(TARGET)
