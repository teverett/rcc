# Builds pcboot.c into pcboot.lib, a relocatable i386-pcbios COFF object - see
# ../vic20/Makefile's own header comment for why "library" here just means --format=coff's
# ordinary output, named with a .lib extension by convention.
RCC    ?= ../../../build/bin/rcc
TARGET := pcboot.lib

$(TARGET): pcboot.c pcboot.h
	$(RCC) --target=i386-pcbios --format=coff --out=$(TARGET) pcboot.c

.PHONY: clean
clean:
	rm -f $(TARGET)
