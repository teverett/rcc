# Builds atari400.c, atari400_cio.c, atari400_gfx.c and atari400_hw.c into
# atari400.lib, atari400_cio.lib, atari400_gfx.lib and atari400_hw.lib,
# relocatable 6502 COFF objects - rcc has no archive/`ar` format of its own
# (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>`
# lookup; see docs/using.md), so "library" here means exactly what
# --format=coff already produces for any object-format compile: one
# ordinary object this directory just names with a .lib extension by
# convention. `--link` takes each as a plain positional
# object, the same as any other .o - see docs/using.md's "Link mode".
# The other three call into atari400.lib, and atari400_gfx.lib into
# atari400_cio.lib, so a program links those too (see atari400.h).
RCC      ?= ../../../build/bin/rcc
TARGET   := atari400.lib
CIO_TARGET := atari400_cio.lib
GFX_TARGET := atari400_gfx.lib
HW_TARGET := atari400_hw.lib

all: $(TARGET) $(CIO_TARGET) $(GFX_TARGET) $(HW_TARGET)

$(TARGET): atari400.c atari400.h
	$(RCC) --target=6502 --format=coff --out=$(TARGET) atari400.c

$(CIO_TARGET): atari400_cio.c atari400.h
	$(RCC) --target=6502 --format=coff --out=$(CIO_TARGET) atari400_cio.c

$(GFX_TARGET): atari400_gfx.c atari400.h
	$(RCC) --target=6502 --format=coff --out=$(GFX_TARGET) atari400_gfx.c

$(HW_TARGET): atari400_hw.c atari400.h
	$(RCC) --target=6502 --format=coff --out=$(HW_TARGET) atari400_hw.c

.PHONY: all clean
clean:
	rm -f $(TARGET) $(CIO_TARGET) $(GFX_TARGET) $(HW_TARGET)
