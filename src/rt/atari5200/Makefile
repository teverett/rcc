# Builds atari5200.c and atari5200_text.c into atari5200.lib and atari5200_text.lib, relocatable
# 6502 COFF objects - see ../atari400/Makefile's own header comment for why "library" here just
# means an ordinary --format=coff object with a .lib extension by convention.
RCC      ?= ../../../build/bin/rcc
TARGET   := atari5200.lib
TEXT_TARGET := atari5200_text.lib

all: $(TARGET) $(TEXT_TARGET)

$(TARGET): atari5200.c atari5200.h
	$(RCC) --target=5200 --format=coff --out=$(TARGET) atari5200.c

$(TEXT_TARGET): atari5200_text.c atari5200.h
	$(RCC) --target=5200 --format=coff --out=$(TEXT_TARGET) atari5200_text.c

.PHONY: all clean
clean:
	rm -f $(TARGET) $(TEXT_TARGET)
