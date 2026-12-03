# Builds vax780.c into vax780.lib, a relocatable vax-KA780 COFF object - see msdos/Makefile's
# own header comment for why "library" here just means --format=coff's ordinary output, named
# with a .lib extension by convention.
RCC      ?= ../../../build/bin/rcc
TARGET   := vax780.lib

$(TARGET): vax780.c vax780.h
	$(RCC) --target=vax-KA780 --format=coff --out=$(TARGET) vax780.c

.PHONY: clean
clean:
	rm -f $(TARGET)
