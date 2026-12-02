# Builds c64.c, c64_sys.c, c64_file.c, c64_iec.c, c64_sid.c, c64_vic.c and c64_cia.c into the
# .lib of the same name each, relocatable 6502 COFF objects - rcc has no archive/`ar` format of
# its own (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>` lookup; see
# docs/using.md), so "library" here means exactly what --format=coff already produces for any
# object-format compile: one ordinary object this directory just names with a .lib extension by
# convention. `--link` takes each as a plain positional object, the same as any other .o - see
# docs/using.md's "Link mode". The linker keeps every byte of every object it is given, so a
# program links only the objects whose functions it uses; all of them need c64.lib (see c64.h).
RCC      ?= ../../../build/bin/rcc
LIBS     := c64.lib c64_sys.lib c64_file.lib c64_iec.lib c64_sid.lib c64_vic.lib c64_cia.lib

all: $(LIBS)

%.lib: %.c c64.h
	$(RCC) --target=6502 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
