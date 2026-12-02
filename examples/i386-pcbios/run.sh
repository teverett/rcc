#!/usr/bin/env bash
# Builds build/main.img if needed, then boots it interactively under qemu-system-i386 with a
# real display - unlike test.py (which boots headlessly over qemu's gdb stub to verify the
# result automatically), this is for actually watching it boot: real BIOS POST, then "hello" at
# the top-left of the screen. Close the qemu window (or Ctrl+C here) to stop it.
#
# Usage: run.sh

set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "qemu-system-i386 not found on PATH - install it (e.g. 'brew install qemu')" >&2
    exit 1
fi

make build/main.img

exec qemu-system-i386 -fda build/main.img
