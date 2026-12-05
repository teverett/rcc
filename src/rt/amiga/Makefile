# Builds amiga.c into amiga.lib, a relocatable 68000 COFF object - rcc has no archive/`ar`
# format of its own (see src/rt/coco/Makefile's own comment on this convention). `--link`
# takes it as a plain positional object, the same as any other .o.
RCC ?= ../../../build/bin/rcc
LIB := amiga.lib

all: $(LIB)

$(LIB): amiga.c amiga.h
	$(RCC) --target=68000-amiga --format=coff --out=$@ amiga.c

.PHONY: all clean
clean:
	rm -f $(LIB)
