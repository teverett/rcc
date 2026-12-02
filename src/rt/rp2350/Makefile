# Builds rp2350.c into rp2350.lib, a relocatable cortex-m33 COFF object - rcc has no archive/
# `ar` format of its own, so "library" here means exactly what --format=coff already produces
# for any object-format compile (see coco/Makefile's own comment for the full explanation).
RCC  ?= ../../../build/bin/rcc
LIB  := rp2350.lib

all: $(LIB)

%.lib: %.c rp2350.h
	$(RCC) --target=cortex-m33 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIB)
