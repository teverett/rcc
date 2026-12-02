#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for `--target=z80-mtx`: same Z80 instruction set/relocations as
// `makeZ80Linker()` (see Z80LinkerFactory.h), but linked at $4000 - the start of RAM on every
// documented MTX configuration (MEMU's own memory map, and every source consulted, agree the
// bottom $4000 is ROM - the monitor plus resident BASIC - with the smallest documented RAM
// config, the MTX500's 32KB, starting right above it; see src/rt/mtx/mtx.h's own header comment
// for the rest of what's and isn't covered). The entry stub sets SP to $C000 - the top of that
// smallest 32KB RAM config - rather than a larger machine's own higher limit, so the same binary
// is safe on every MTX model without needing to probe installed RAM first.
std::unique_ptr<TargetLinker> makeMtxLinker();

}  // namespace rcc
