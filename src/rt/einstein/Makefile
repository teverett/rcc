# Builds einstein.c into einstein.lib - see src/rt/kaypro/Makefile's own header comment for why
# "library" here means exactly what --format=coff already produces for any object-format compile.
RCC      ?= ../../../build/bin/rcc
TARGET   := einstein.lib

$(TARGET): einstein.c einstein.h
	$(RCC) --target=z80-einstein --format=coff --out=$(TARGET) einstein.c

.PHONY: clean
clean:
	rm -f $(TARGET)
