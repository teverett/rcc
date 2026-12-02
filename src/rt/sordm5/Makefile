# Builds sordm5.c into sordm5.lib - see src/rt/trs80/Makefile's own header comment for what
# ".lib" means here (an ordinary --format=coff object, just named by convention - rcc has no
# archive format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := sordm5.lib

$(TARGET): sordm5.c sordm5.h
	$(RCC) --target=z80-sordm5 --format=coff --out=$(TARGET) sordm5.c

.PHONY: clean
clean:
	rm -f $(TARGET)
