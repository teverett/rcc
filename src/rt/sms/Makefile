# Builds sms.c into sms.lib - see src/rt/trs80/Makefile's own header comment for what ".lib"
# means here.
RCC      ?= ../../../build/bin/rcc
TARGET   := sms.lib

$(TARGET): sms.c sms.h
	$(RCC) --target=z80-sms --format=coff --out=$(TARGET) sms.c

.PHONY: clean
clean:
	rm -f $(TARGET)
