# Builds gameboy.c, gameboy_lcd.c, gameboy_timer.c and gameboy_sound.c into the .lib of the same
# name each, relocatable SM83 COFF objects - see src/rt/coleco/Makefile's own header comment for
# what ".lib" means here (an ordinary --format=coff object, not a real archive). gameboy_lcd.lib,
# gameboy_timer.lib and gameboy_sound.lib all call gameboy.c's gameboy_peek()/gameboy_poke(), so a
# program using any of them links gameboy.lib too.
RCC      ?= ../../../build/bin/rcc
LIBS     := gameboy.lib gameboy_lcd.lib gameboy_timer.lib gameboy_sound.lib

all: $(LIBS)

%.lib: %.c gameboy.h
	$(RCC) --target=sm83-gameboy --format=coff --out=$@ $<

.PHONY: all clean
clean:
	rm -f $(LIBS)
