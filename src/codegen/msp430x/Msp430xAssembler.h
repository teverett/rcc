#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This target's own custom COFF/object-format machine ID (no real one exists for this dialect).
constexpr uint16_t kMsp430xCoffMachine = 0x1430;

// Load/entry address for a linked whole program; matches Msp430xCodegen.cpp's raw-format
// kBaseAddress.
constexpr uint32_t kMsp430xBaseAddress = 0x1000;

// `kMsp430xRelocAbs16`: little-endian 16-bit additive patch (an immediate `#addr`, absolute
// `&addr`, indexed offset, or `dw` word holding a symbol's address).
constexpr uint16_t kMsp430xRelocAbs16 = 1;
// `kMsp430xRelocRel16`: a symbolic-mode (As=01, PC source/destination register) extra word.
// The word holds the constant addend; the linker stores `symbol + addend - (siteFinalAddr +
// 2)`, the displacement from the PC after the extra word is fetched.
constexpr uint16_t kMsp430xRelocRel16 = 2;

// An in-process two-pass assembler for the full TI MSP430/MSP430X instruction set (the 16-bit
// MSP430 core plus the 20-bit-address MSP430X extensions), in TI assembler operand syntax:
// `Rn` (register mode), `@Rn` (indirect register), `@Rn+` (indirect autoincrement), `#expr`
// (immediate), `X(Rn)` (indexed), a bare symbol/`.` (symbolic, PC-relative) and `&expr`
// (absolute). `R0`/`PC`, `R1`/`SP`, `R2`/`SR`/`CG1`, `R3`/`CG2` are accepted as register
// aliases; register mode on R2/R3 with a non-register source addressing mode (`As` 01/10/11)
// reads one of the hardware constant generator's values (0, 1, 2, 4, 8, -1) with no extra
// word, exactly as real MSP430 hardware does - this assembler only has to encode the
// register number and `As` field correctly for that to work, so no special-cased constant-
// generator logic is needed here.
//
// Every MSP430X extended double-/single-operand instruction (`MOVX`/`ADDX`/.../`RRCX`/
// `RRAX`/`PUSHX`/`SWPBX`/`SXTX`/`RRUX`) needs an explicit `.B`, `.W` or `.A` suffix. `RPT
// #n`/`RPT Rn` on its own line sets the repeat field of the very next instruction's own
// register-mode extension word (only valid immediately before an MSP430X instruction whose
// own operands are all register-direct).
//
// Directives: `org`, `dw`/`.word`, `db`/`.byte`, `even`/`.even`, `name = expr`.
//
// Throws std::runtime_error on any assembly error. `__asmline N` lines map the lines after
// them to C source lines N, N+1, ... (`__asmline 0` ends the mapping), so an error inside an
// `asm { }` block names its C source line.
std::string assembleMsp430x(const std::string &asmText);

// The separate-compilation entry point: assembles `asmText` (generated with `org 0`) like
// assembleMsp430x(), except an undefined symbol is deferred as a relocation instead of a hard
// error. Returns the format-neutral ObjectFile; never touches a real object-format byte layout.
ObjectFile assembleMsp430xObject(const std::string &asmText);

std::string assembleMsp430xDebugMap(const std::string &asmText, const std::string &sourcePath,
                                     const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
