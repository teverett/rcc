#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This dialect's own machine ID; not a registered COFF value.
constexpr uint16_t kMipsCoffMachine = 0x4000;

// Must match MipsCodegen.cpp's own kBaseAddress so linked and
// single-file programs load at the same address.
constexpr uint32_t kMipsBaseAddress = 0x80010000u;

// Local relocation kinds, not GenericLinker.h's RelocKinds: LUI/ORI
// address loads and J/JAL's 26-bit field aren't plain additive patches.
// Hi/Lo: upper/lower 16 bits of an address, split across an adjacent
// LUI/ORI pair (always 4 bytes apart, so the linker's Hi patch can
// find the paired Lo site at +4 for carry-correct 32-bit patching).
constexpr uint16_t kMipsRelocHi = 1;
constexpr uint16_t kMipsRelocLo = 2;
// J/JAL's 26-bit instr_index field: (address & 0x0FFFFFFF) >> 2.
constexpr uint16_t kMipsRelocJump = 3;
// A plain 32-bit data word (`dw`); ordinary additive patch.
constexpr uint16_t kMipsRelocAbs32 = 4;

// Two-pass big-endian assembler for the MIPS II 32-bit integer
// instruction set plus the R4000 CP0 instructions (MFC0/MTC0, TLBR/
// TLBWI/TLBWR/TLBP, ERET, CACHE); tests/isa/mips.txt lists every form.
// Registers are the o32 names or `$0`..`$31` (with or without `$`);
// memory operands are `disp(base)`. LUI/ORI take a label operand as that
// address's upper/lower 16 bits. Pseudo-instructions: nop, move, not,
// neg, negu, li, la, b, bal, beqz, bnez. The rcc dialect adds
// `ldind`/`ldindb`/`ldindbu`/`ldindh`/`ldindhu`/`stind`/`stindb`/
// `stindh base,rt[,disp]` (LW/LB/LBU/LH/LHU/SW/SB/SH), which is what
// MipsCodegen.cpp emits.
//
// Branch and jump delay slots are not filled or reordered: the word
// after a transfer is always its delay slot, and a transfer placed in
// another's delay slot is rejected. Load-use and HI/LO hazards are the
// writer's responsibility.
// Throws std::runtime_error on any assembly error; an error inside an
// `asm { }` block names its C source line.
std::string assembleMips(const std::string &asmText);

// Separate-compilation entry point: assembles `asmText` (emitted with
// `org 0`) like assembleMips(), but defers undefined symbols as
// relocations instead of failing, and additionally relocates every
// local address reference against the reserved pseudo-symbol ".."
// (see GenericLinker.h) since the object has no fixed base address yet.
ObjectFile assembleMipsObject(const std::string &asmText);

std::string assembleMipsDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
