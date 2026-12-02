#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// The `--target=z80-coleco` linker: the Z80's instruction set and relocations (see
// Z80LinkerFactory.h), with the ColecoVision cartridge header and entry sequence from
// codegen/z80/Z80ColecoEntry.h as the entry object, the shared scratch cells and every object's
// `ram` storage placed in the console's RAM from kColecoRamBase, each object's kZ80RamInitLabel
// routine called before `main`, and a link error when that RAM would run past kColecoRamDataLimit.
std::unique_ptr<TargetLinker> makeColecoLinker();

}  // namespace rcc
