# Builds sun2.c into sun2.lib, a relocatable 68010 COFF object - rcc has no archive/`ar`
# format of its own (see src/rt/coco/Makefile's own comment on this convention). `--link`
# takes it as a plain positional object, the same as any other .o.
RCC ?= ../../../build/bin/rcc
LIB := sun2.lib

all: $(LIB)

$(LIB): sun2.c sun2.h
	$(RCC) --target=68010-sun2 --format=coff --out=$@ sun2.c

.PHONY: all clean
clean:
	rm -f $(LIB)
