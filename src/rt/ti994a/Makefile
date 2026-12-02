# Builds ti994a.c, ti994a_font.c, ti994a_video.c, ti994a_bitmap.c, ti994a_cru.c and
# ti994a_sound.c into the .lib of the same name each - ordinary --format=coff objects named by
# convention (rcc has no archive format of its own; see src/rt/coleco/Makefile). ti994a.lib's text modes call into
# ti994a_font.lib, and ti994a_video.lib, ti994a_bitmap.lib and ti994a_sound.lib call into
# ti994a.lib.
RCC      ?= ../../../build/bin/rcc
LIBS     := ti994a.lib ti994a_font.lib ti994a_video.lib ti994a_bitmap.lib ti994a_cru.lib ti994a_sound.lib

all: $(LIBS)

%.lib: %.c ti994a.h
	$(RCC) --target=tms9900 --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
