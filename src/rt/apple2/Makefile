# Builds apple2.c into apple2.lib, a relocatable 6502 COFF object - rcc has
# no archive/`ar` format of its own (ArchiveReader.h only *reads* archives,
# for hosted-target `-l<name>` lookup; see docs/using.md), so "library" here
# means exactly what --format=coff already produces for any object-format
# compile: one ordinary object this directory just names with a .lib
# extension by convention. `--link` takes it as a plain positional object,
# the same as any other .o - see docs/using.md's "Link mode".
RCC      ?= ../../../build/bin/rcc
TARGET   := apple2.lib
PRODOS_TARGET := apple2_prodos.lib
BASIC_TARGET := basic_apple2.lib
PASCAL_TARGET := pascal_apple2.lib

all: $(TARGET) $(PRODOS_TARGET) $(BASIC_TARGET) $(PASCAL_TARGET)

$(TARGET): apple2.c apple2.h
	$(RCC) --target=6502 --format=coff --out=$(TARGET) apple2.c

# The ProDOS MLI wrappers (see apple2_prodos.h), linked alongside apple2.lib
# by a ProDOS program. The linker keeps or drops whole objects, so keeping
# them out of apple2.lib keeps them out of programs that don't use them.
$(PRODOS_TARGET): apple2_prodos.c apple2_prodos.h apple2.h
	$(RCC) --target=6502 --format=coff --out=$(PRODOS_TARGET) apple2_prodos.c

# The BASIC frontend's runtime calls (see basic_apple2.h), built on
# apple2.c and linked alongside apple2.lib by a BASIC program.
$(BASIC_TARGET): basic_apple2.c basic_apple2.h apple2.h
	$(RCC) --target=6502 --format=coff --out=$(BASIC_TARGET) basic_apple2.c

# The Pascal frontend's runtime calls (see pascal_apple2.h), built on
# apple2.c and linked alongside apple2.lib by a Pascal program.
$(PASCAL_TARGET): pascal_apple2.c pascal_apple2.h apple2.h
	$(RCC) --target=6502 --format=coff --out=$(PASCAL_TARGET) pascal_apple2.c

.PHONY: all clean
clean:
	rm -f $(TARGET) $(PRODOS_TARGET) $(BASIC_TARGET) $(PASCAL_TARGET)
