#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// The `--target=z80-msx` linker: the Z80's instruction set and relocations (see
// Z80LinkerFactory.h), based at the cartridge's $4000 with the header and entry sequence from
// codegen/z80/Z80MsxEntry.h as the entry object, the shared scratch cells and every object's `ram`
// storage placed in page 3 RAM from kMsxRamBase, each object's kZ80RamInitLabel routine called
// before `main`, and a link error when that RAM would run past kMsxRamDataLimit.
std::unique_ptr<TargetLinker> makeMsxLinker();

// The `--target=z80-msx2` linker: the same cartridge header at $4000 with a `ld sp`/`call fn_main`
// entry, and every global and scratch cell linked into the image alongside the code.
std::unique_ptr<TargetLinker> makeMsx2Linker();

}  // namespace rcc
