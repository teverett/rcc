#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom, non-registered COFF machine ID. Distinct from mc68328's despite sharing
// the 68000 instruction set, since the two use incompatible entry sequences
// (direct PC set vs. reset-vector table) and must not be linked together.
constexpr uint16_t kM68kCoffMachine = 0x6800;

// Load address for linked programs; matches the raw-format entry address so
// linked and single-file output behave identically.
constexpr uint32_t kM68kBaseAddress = 0x1000;

// The only relocation kind needed: a big-endian 32-bit absolute patch (68000 is
// big-endian). A branch or pc-relative reference must stay within one object file.
constexpr uint16_t kM68kRelocAbs32 = 1;

// Two-pass assembler for the full MC68000 instruction set in Motorola syntax: `move.l #5,d0`,
// `(a0)`, `(a0)+`, `-(sp)`, `8(a6)`, `4(a0,d1.w)`, `label(pc)`, `label.w`, `#imm`, register
// lists such as `d0-d3/a2`. A bare expression operand is an absolute long address. A Bcc/BRA/BSR
// without a size suffix is the 16-bit-displacement form; `.s` selects the 8-bit one. An immediate
// source to ADD/SUB/AND/OR/EOR/CMP becomes the matching ADDI/SUBI/... form (ADDA/SUBA/CMPA for an
// address-register destination). Directives: `org`, `dc.b/.w/.l` (also `db`/`dw`/`dl`), `ds.b/.w/.l`,
// `even`, `name = expr`/`name equ expr`. Every instruction must start at an even address.
// Instructions of later 680x0 parts and coprocessors are rejected. Throws std::runtime_error on
// any assembly error; an error inside an `asm { }` block names its C source line.
std::string assembleM68k(const std::string &asmText);

// Separate-compilation entry point: assembles `asmText` (emitted with org 0) like
// assembleM68k(), but defers undefined symbols as relocations instead of erroring,
// and additionally relocates every absolute reference, even to a same-file label,
// against the reserved pseudo-symbol ".." since labels resolve to an offset from
// org 0 until the link-time base is added.
ObjectFile assembleM68kObject(const std::string &asmText);


std::string assembleM68kDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
