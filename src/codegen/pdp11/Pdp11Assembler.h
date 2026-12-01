#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This target's own custom COFF/object-format machine ID (no real one exists for this dialect).
constexpr uint16_t kPdp11CoffMachine = 0x1121;

// Load/entry address for a linked whole program; matches Pdp11Codegen.cpp's raw-format kBaseAddress.
constexpr uint32_t kPdp11BaseAddress = 0x1000;

// `kPdp11RelocAbs16`: little-endian 16-bit additive patch (an immediate, absolute, index or
// `dw` word holding a symbol's address).
constexpr uint16_t kPdp11RelocAbs16 = 1;
// `kPdp11RelocRel16`: a PC-relative (mode 67/77) extension word. The word holds the constant
// addend; the linker stores `symbol + addend - (siteFinalAddr + 2)`, the displacement from the
// PC after the word is fetched.
constexpr uint16_t kPdp11RelocRel16 = 2;

// An in-process two-pass assembler for the PDP-11/70 instruction set with the FP11 floating
// point processor, in MACRO-11 operand syntax: `Rn`, `(Rn)`/`@Rn`, `(Rn)+`, `@(Rn)+`, `-(Rn)`,
// `@-(Rn)`, `X(Rn)`, `@X(Rn)` (`@(Rn)` is `@0(Rn)`), `#n`, `@#addr`, `addr` (PC-relative) and
// `@addr`. FP11 operands name accumulators `ac0`-`ac5` (or `f0`-`f5`). Numbers are decimal,
// octal with a leading 0, or hex with 0x; `.` is the address of the current instruction.
// Directives: `org`, `dw`/`.word`, `db`/`.byte`, `even`/`.even`, `name = expr`.
//
// Throws std::runtime_error on any assembly error. `__asmline N` lines map the lines after them
// to C source lines N, N+1, ... (`__asmline 0` ends the mapping), so an error inside an
// `asm { }` block names its C source line.
std::string assemblePdp11(const std::string &asmText);

// The separate-compilation entry point: assembles `asmText` (generated with `org 0`) like
// assemblePdp11(), except an undefined symbol is deferred as a relocation instead of a hard
// error. Returns the format-neutral ObjectFile; never touches a real object-format byte layout.
ObjectFile assemblePdp11Object(const std::string &asmText);

std::string assemblePdp11DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

}  // namespace rcc
