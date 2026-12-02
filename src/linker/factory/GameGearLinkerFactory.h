#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// The `--target=z80-gamegear` linker: the Z80's instruction set and relocations (see
// Z80LinkerFactory.h), based at $0000 with the entry sequence from codegen/z80/Z80SegaEntry.h as
// the entry object, the shared scratch cells and every object's `ram` storage placed in the
// console's RAM from kSegaRamBase, each object's kZ80RamInitLabel routine called before `main`,
// and a link error when that RAM would run past kSegaRamDataLimit.
std::unique_ptr<TargetLinker> makeGameGearLinker();

}  // namespace rcc
