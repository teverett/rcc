# Builds oric.c, oric_hires.c and oric_via.c into the .lib of the same name each, relocatable
# 6502 COFF objects - rcc has no archive/`ar` format of its own, so a "library" here is one
# ordinary object named with a .lib extension by convention. `--link` takes each as a plain
# positional object (see docs/using.md's "Link mode"). The linker keeps every byte of every object
# it is given, so a program links only the objects whose functions it uses; oric_hires.lib needs
# oric.lib.
RCC      ?= ../../../build/bin/rcc
LIBS     := oric.lib oric_hires.lib oric_via.lib

all: $(LIBS)

%.lib: %.c oric.h
	$(RCC) --target=6502 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
