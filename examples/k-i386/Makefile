EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.bin

$(BUILD_DIR):
	mkdir -p "$@"

# --target=i386 with no '-<host>' suffix is freestanding/bare-metal
# (see docs/using.md's own --target entry); --format=raw on this
# target is a real Multiboot image (I386Codegen.cpp's own generate()),
# so qemu's '-kernel' loader below lands it running in 32-bit
# protected mode directly, the same way a real GRUB would.
$(BUILD_DIR)/main.bin: main.k | $(BUILD_DIR)
	$(RCC) --target=i386 --format=raw --dump-ir --out="$@" "$<"

# Boots main.bin under qemu-system-i386 (test.py) and reads main()'s
# return value back out of EAX - see that script's own header comment.
test: $(BUILD_DIR)/main.bin
	@if command -v qemu-system-i386 >/dev/null 2>&1; then \
		python3 "test.py" "$(BUILD_DIR)/main.bin"; \
	else \
		echo "qemu-system-i386 not found on PATH - install it (e.g. 'brew install qemu') - skipping"; \
	fi

clean:
	rm -rf "$(BUILD_DIR)"
