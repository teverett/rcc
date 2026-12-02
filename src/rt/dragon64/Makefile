# Builds dragon64.c, dragon64_input.c, dragon64_sound.c, dragon64_video.c, dragon64_io.c and
# dragon64_serial.c into the .lib of the same name each, relocatable 6809 COFF objects - rcc has no archive/`ar` format
# of its own (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>` lookup; see
# docs/using.md), so "library" here means exactly what --format=coff already produces for any
# object-format compile: one ordinary object this directory names with a .lib extension by
# convention. `--link` takes each as a plain positional object, the same as any other .o - see
# docs/using.md's "Link mode". The linker keeps every byte of every object it is given, so a
# program links only the objects whose functions it uses; none of them depends on another.
RCC      ?= ../../../build/bin/rcc
LIBS     := dragon64.lib dragon64_input.lib dragon64_sound.lib dragon64_video.lib dragon64_io.lib dragon64_serial.lib

all: $(LIBS)

%.lib: %.c dragon64.h
	$(RCC) --target=6809 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
