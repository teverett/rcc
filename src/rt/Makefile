# Builds every runtime library under src/rt/ by delegating to each one's own
# Makefile - see apple2/Makefile, msdos/Makefile, pcbios/Makefile, pcboot/Makefile, trs80/Makefile, coleco/
# Makefile, coco/Makefile, dragon32/Makefile, dragon64/Makefile, vic20/Makefile, c64/Makefile,
# atari400/Makefile, atari5200/Makefile, oric/Makefile, bbc/Makefile, vex/Makefile, vectrex/Makefile,
# altair/Makefile, imsai/Makefile, h8/Makefile, intv/Makefile, msx/Makefile, msx2/Makefile, sms/Makefile, gamegear/Makefile,
# h89/Makefile, sol20/Makefile, kaypro/Makefile, sordm5/Makefile, mtx/Makefile, lynx/Makefile,
# mod80/Makefile, einstein/Makefile, ace/Makefile, rp2350/Makefile, gameboy/Makefile,
# snes/Makefile, vax780/Makefile, ipx/Makefile, sun2/Makefile, esp8266/Makefile, and amiga/Makefile.
SUBDIRS := apple2 msdos pcbios pcboot abios trs80 coleco coco dragon32 dragon64 vic20 c64 atari400 atari5200 oric bbc zxspectrum cpc zx81 ti994a vex vectrex altair imsai h8 intv msx msx2 sms gamegear h89 sol20 kaypro sordm5 mtx lynx mod80 einstein ace rp2350 gameboy snes vax780 ipx sun2 esp8266 amiga

.PHONY: all clean $(SUBDIRS)

all: $(SUBDIRS)

$(SUBDIRS):
	$(MAKE) -C $@

clean:
	for d in $(SUBDIRS); do $(MAKE) -C $$d clean; done
