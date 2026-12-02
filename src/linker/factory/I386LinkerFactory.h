#pragma once

#include <cstdint>
#include <memory>

#include "codegen/i386/I386Assembler.h"
#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for i386. The synthesized entry object owns the Multiboot header (which
// must be first in the linked image) and the PIC-masking sequence (which must run before any user
// code that might call `_ion()`), followed by `call fn_main` and a halt loop.
std::unique_ptr<TargetLinker> makeI386Linker();

// Builds a GenericLinker for `--target=i386-pcbios`: no Multiboot header (there is no
// Multiboot-aware loader involved - a PcBiosBootSector loads this directly via INT 13h and jumps
// straight to it, already in flat 32-bit protected mode), so the entry object is just the
// PIC-masking sequence followed by `call fn_main` and a halt loop, placed at `baseAddress`.
std::unique_ptr<TargetLinker> makeI386PcBiosLinker(uint32_t baseAddress = kI386PcBiosBaseAddress);

}  // namespace rcc
