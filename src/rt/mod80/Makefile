# Builds mod80.c into mod80.lib - see src/rt/trs80/Makefile's own header comment
# for what ".lib" means here (an ordinary --format=coff object, just named
# by convention - rcc has no archive format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := mod80.lib

$(TARGET): mod80.c mod80.h
	$(RCC) --target=8080 --format=coff --out=$(TARGET) mod80.c

.PHONY: clean
clean:
	rm -f $(TARGET)
