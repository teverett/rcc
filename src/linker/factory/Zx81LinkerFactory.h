#pragma once

#include <cstdint>
#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Default load address for `--target=z80-zx81`: $6000, the bottom of the top 8K of a 16K ZX81's
// RAM ($4000-$7FFF), reserved from BASIC by lowering RAMTOP to 24576 and typing NEW. Code must
// sit below $8000: the ZX81 treats an opcode fetch from $8000-$FFFF with bit 6 clear as video
// output and executes a NOP instead.
constexpr uint32_t kZx81BaseAddress = 0x6000;

// Builds a GenericLinker for `--target=z80-zx81`: the same Z80 instruction set/relocations as
// `makeZ80Linker()` (see Z80LinkerFactory.h), linked at `baseAddress`, with an entry object for a
// program started from BASIC with `USR`. The entry keeps BASIC's own stack and IY/I values,
// switches to FAST mode (ROM $0F23) before calling `main` because compiled code uses IX as its
// frame pointer and the ROM's SLOW-mode NMI handler jumps through IX, switches back to SLOW
// (ROM $0F2B) afterwards if CDFLAG bit 6 showed SLOW on entry, and returns `main`'s result in BC,
// which is the value `USR` gives back to BASIC.
std::unique_ptr<TargetLinker> makeZx81Linker(uint32_t baseAddress = kZx81BaseAddress);

}  // namespace rcc
