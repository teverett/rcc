#pragma once

#include <memory>

#include "codegen/sm83/SM83Assembler.h"
#include "linker/Linker.h"

namespace rcc {

// Assembly defining every memory cell SM83Codegen.cpp's generate() declares only in
// whole-program mode: the ac/_bc/cx/dx/ptr/fp pseudo-registers and the wide (`long`/`long long`)
// scratch cells wa*/wb*/wr*/wret*/wacc. The entry object ends with it, reserved as `ram` labels
// (see SM83Assembler.h), since a separately compiled object only references these cells via
// external relocation.
extern const char *const kSM83SharedCellsAsm;

// Builds the `--target=sm83-gameboy` linker: Abs16 relocations, `ram` storage placed from
// kGameboyRamBase, and a synthesized entry object (SM83GameboyEntry.h's cartridge header/entry
// sequence, followed by kSM83SharedCellsAsm as `ram` cells). Fails the link if the objects'
// globals need more RAM than fits below kGameboyStackTop.
std::unique_ptr<TargetLinker> makeGameboyLinker();

}  // namespace rcc
