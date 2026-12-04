#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for `--target=z80-lynx`: same Z80 instruction set/relocations as
// `makeZ80Linker()` (see Z80LinkerFactory.h), but linked at $6000 with its own entry stub, which
// sets SP to $E000. MAME's own camplynx.cpp (src/mame/camputers/camplynx.cpp) confirms both
// addresses land inside the one 32KB window ($6000-$DFFF) the Camputers Lynx's own memory-paging
// hardware already maps to contiguous, read/write RAM at power-on reset, with no banking
// register ever written - see src/rt/lynx/lynx.h's own header comment for why nothing else
// touches that register. Unlike every other z80-machine target in this project, the bottom of
// the Lynx's own address space ($0000-$5FFF) is ROM at reset, not RAM, so this target's entry
// stub - like src/rt/sordm5's own $2000 - has to land somewhere already guaranteed writable
// rather than at $0000.
std::unique_ptr<TargetLinker> makeLynxLinker();

}  // namespace rcc
