# Builds gamegear.c into gamegear.lib - see src/rt/trs80/Makefile's own header comment for what
# ".lib" means here.
RCC      ?= ../../../build/bin/rcc
TARGET   := gamegear.lib

$(TARGET): gamegear.c gamegear.h
	$(RCC) --target=z80-gamegear --format=coff --out=$(TARGET) gamegear.c

.PHONY: clean
clean:
	rm -f $(TARGET)
