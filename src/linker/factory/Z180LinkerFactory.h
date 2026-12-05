#pragma once

#include <cstdint>
#include <memory>

#include "codegen/z180/Z180Assembler.h"
#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for Z180: Abs16 relocations, and a synthesized entry object (set up the
// stack, `call fn_main`, halt, then every ac/bc/cx/dx/ptr/wa*/wb*/wr*/wret*/wacc pseudo-register
// cell Z180Codegen.cpp's generate() declares only in whole-program mode).
//
// This target is processor-only (see Z180Codegen.h's own header comment): there's no
// `z180-<machine>` variant, so unlike Z80LinkerFactory.h there's no cartridge/ROM linker here -
// every `ram` label (if a hand-written `asm {}` block uses one) is placed from address 0, and the
// output formats offered are the plain containers useful on any machine, not a machine-specific
// one.
//
// A non-default `baseAddress` links at somewhere other than the ordinary `kZ180BaseAddress`
// ($8000).
std::unique_ptr<TargetLinker> makeZ180Linker(uint32_t baseAddress = kZ180BaseAddress);

}  // namespace rcc
