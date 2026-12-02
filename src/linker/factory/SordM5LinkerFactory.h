#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for `--target=z80-sordm5`: same Z80 instruction set/relocations as
// `makeZ80Linker()` (see Z80LinkerFactory.h), but linked at $2000 (the Sord M5's own fixed
// cartridge ROM window - see src/rt/sordm5/sordm5.h's own header comment) with its own entry
// stub, which sets SP to $8000 (one past the top of the M5's own 4K internal RAM, $7000-$7FFF -
// the only writable memory a plain cartridge has, unlike plain `z80`'s own entry stub, which
// assumes $FF00 is itself ordinary RAM). There's no cartridge header to synthesize the way
// `z80-coleco`'s/`z80-msx`'s own entry objects do - the M5's monitor ROM jumps straight to
// $2000 with no signature check first.
std::unique_ptr<TargetLinker> makeSordM5Linker();

}  // namespace rcc
