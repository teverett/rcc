# Builds h8.c into h8.lib - see src/rt/trs80/Makefile's own header comment
# for what ".lib" means here (an ordinary --format=coff object, just named
# by convention - rcc has no archive format of its own).
RCC      ?= ../../../build/bin/rcc
TARGET   := h8.lib

$(TARGET): h8.c h8.h
	$(RCC) --target=8080 --format=coff --out=$(TARGET) h8.c

.PHONY: clean
clean:
	rm -f $(TARGET)
