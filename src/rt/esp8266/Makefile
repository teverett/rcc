# Builds esp8266.c into esp8266.lib, a relocatable COFF object - rcc has no archive/`ar` format
# of its own (see src/rt/coco/Makefile's own comment on this convention). `--link` takes it as
# a plain positional object, the same as any other .o.
RCC ?= ../../../build/bin/rcc
LIB := esp8266.lib

all: $(LIB)

$(LIB): esp8266.c esp8266.h
	$(RCC) --target=esp8266 --format=coff --out=$@ esp8266.c

.PHONY: all clean
clean:
	rm -f $(LIB)
