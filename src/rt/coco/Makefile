# Builds coco.c, coco_input.c, coco_sound.c and coco_video.c into the .lib of the same name
# each, relocatable 6809 COFF objects - rcc has no archive/`ar` format of its own
# (ArchiveReader.h only *reads* archives, for hosted-target `-l<name>` lookup; see
# docs/using.md), so "library" here means exactly what --format=coff already produces for any
# object-format compile: one ordinary object this directory names with a .lib extension by
# convention. `--link` takes each as a plain positional object, the same as any other .o - see
# docs/using.md's "Link mode". The linker keeps every byte of every object it is given, so a
# program links only the objects whose functions it uses; none of them depends on another.
RCC      ?= ../../../build/bin/rcc
LIBS     := coco.lib coco_input.lib coco_sound.lib coco_video.lib

all: $(LIBS)

%.lib: %.c coco.h
	$(RCC) --target=6809 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
