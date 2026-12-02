# Builds vic20.c, vic20_con.c, vic20_kernal.c, vic20_sys.c, vic20_file.c, vic20_iec.c, vic20_vic.c
# and vic20_io.c into the .lib
# of the same name each, relocatable 6502 COFF objects - rcc has no archive/`ar` format of its own
# (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>` lookup; see docs/using.md),
# so "library" here means exactly what --format=coff already produces for any object-format
# compile: one ordinary object this directory names with a .lib extension by convention. `--link`
# takes each as a plain positional object, the same as any other .o - see docs/using.md's "Link
# mode". The linker keeps every byte of every object it is given, so a program links only the
# objects whose functions it uses (see vic20.h).
RCC      ?= ../../../build/bin/rcc
LIBS     := vic20.lib vic20_con.lib vic20_kernal.lib vic20_sys.lib vic20_file.lib vic20_iec.lib \
            vic20_vic.lib vic20_io.lib

all: $(LIBS)

%.lib: %.c vic20.h
	$(RCC) --target=6502 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
