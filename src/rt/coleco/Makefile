# Builds coleco.c, coleco_video.c, coleco_input.c and coleco_sound.c into the .lib of the same
# name each, relocatable Z80 COFF objects - rcc has no archive/`ar` format of its own
# (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>` lookup; see
# docs/using.md), so "library" here means exactly what --format=coff already produces for any
# object-format compile: one ordinary object this directory names with a .lib extension by
# convention. `--link` takes each as a plain positional object, the same as any other .o - see
# docs/using.md's "Link mode". coleco_video.lib, coleco_input.lib and coleco_sound.lib all call
# into coleco.lib, so a program using any of them links coleco.lib too.
RCC      ?= ../../../build/bin/rcc
LIBS     := coleco.lib coleco_video.lib coleco_input.lib coleco_sound.lib

all: $(LIBS)

%.lib: %.c coleco.h
	$(RCC) --target=z80-coleco --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
