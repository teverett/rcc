EXAMPLE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
BUILD_DIR ?= build

include $(EXAMPLE_DIR)../examples.mk

.PHONY: all test clean

all: $(BUILD_DIR)/main.bin $(BUILD_DIR)/string.bin $(BUILD_DIR)/list.bin

$(BUILD_DIR):
	mkdir -p "$@"

# --target=i386 with no '-<host>' suffix is freestanding/bare-metal
# (see docs/using.md's own --target entry); --format=raw on this
# target is a real Multiboot image (I386Codegen.cpp's own generate()),
# so qemu's '-kernel' loader below lands it running in 32-bit
# protected mode directly, the same way a real GRUB would.
$(BUILD_DIR)/main.bin: main.k | $(BUILD_DIR)
	$(RCC) --target=i386 --format=raw --dump-ir --out="$@" "$<"

# string.k/list.k are each their own standalone program (their own
# main()), not something main.k links against - see their own header
# comments for why (KFrontend.cpp scopes a file's classes to that file
# alone).
$(BUILD_DIR)/string.bin: string.k | $(BUILD_DIR)
	$(RCC) --target=i386 --format=raw --dump-ir --out="$@" "$<"

$(BUILD_DIR)/list.bin: list.k | $(BUILD_DIR)
	$(RCC) --target=i386 --format=raw --dump-ir --out="$@" "$<"

# Boots main.bin/string.bin/list.bin under qemu-system-i386 (test.py/
# test_string.py/test_list.py) and reads each one's own main()'s
# return value back out of EAX - see those scripts' own header
# comments.
test: $(BUILD_DIR)/main.bin $(BUILD_DIR)/string.bin $(BUILD_DIR)/list.bin
	@if command -v qemu-system-i386 >/dev/null 2>&1; then \
		python3 "test.py" "$(BUILD_DIR)/main.bin"; \
		python3 "test_string.py" "$(BUILD_DIR)/string.bin"; \
		python3 "test_list.py" "$(BUILD_DIR)/list.bin"; \
	else \
		echo "qemu-system-i386 not found on PATH - install it (e.g. 'brew install qemu') - skipping"; \
	fi

clean:
	rm -rf "$(BUILD_DIR)"
