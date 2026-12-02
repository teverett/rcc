# Builds bbc.c, bbc_vdu.c, bbc_sys.c, bbc_word.c, bbc_file.c and bbc_args.c
# into the .lib of the same name each, relocatable 6502 COFF objects - rcc
# has no archive/`ar` format of its own (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>`
# lookup; see docs/using.md), so "library" here means exactly what
# --format=coff already produces for any object-format compile: one
# ordinary object this directory just names with a .lib extension by
# convention. `--link` takes each as a plain positional object, the same as
# any other .o - see docs/using.md's "Link mode". The linker keeps every
# byte of every object it is given, so a program links only the objects
# whose functions it uses; all of them need bbc.lib (see bbc.h).
RCC      ?= ../../../build/bin/rcc
LIBS     := bbc.lib bbc_vdu.lib bbc_sys.lib bbc_word.lib bbc_file.lib bbc_args.lib

all: $(LIBS)

%.lib: %.c bbc.h
	$(RCC) --target=6502 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
