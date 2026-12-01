#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This project's own non-registered COFF machine ID for the M16C; checked by
// M16cLinkerFactory.cpp against `--target=m16c`.
constexpr uint16_t kM16cCoffMachine = 0x16C3;

// Load/start address for a whole program; must match M16cCodegen.cpp's
// raw-format `kBaseAddress` so a linked program behaves like a single-file one.
constexpr uint32_t kM16cBaseAddress = 0x0400;

// Relocation kinds: a little-endian 16-bit absolute field (abs16 operands, dsp:16 displacements,
// `dw`), and a little-endian 24-bit field holding a 20-bit address (JMP.A/JSR.A targets, LDE/STE
// abs20 and dsp:20, JMPI/JSRI dsp:20).
constexpr uint16_t kM16cRelocAbs16 = 1;
constexpr uint16_t kM16cRelocAbs24 = 2;

// Two-pass (plus jump-relaxation passes) assembler for the Renesas M16C/60 instruction set, emitting
// real M16C machine code.
//
// Dialect, mapped onto the shared grammar (grammar/rccasm/RccAsm.g4):
//   - immediate (#IMM): a bare all-number expression, e.g. `mov.w 5,r0`, `add.b -1,r0l`
//   - abs16 (and abs20 for lde/ste/ldctx): a bare label expression (`g_x`, `g_x+2`) or a bracketed
//     address with no register (`[0x3e0]`)
//   - [A0], [A1]: `[a0]`, `[a1]`; dsp:8/16[A0/A1/SB]: `[a0+n]`, `[sb+n]` (dsp:8 when n is a number
//     0-255, else dsp:16); dsp:8[FB]: `[fb-n]` (-128..127); dsp:8[SP] (mov only): `[sp+n]`
//   - the format specifier follows the size: `mov.w:q`, `add.b:s`, `mov.b:z`, `bset:s`; without
//     one, the shortest format that encodes the operands is used
//   - bit operands: `bit,reg` (bit 0-15), `bit,[sb+n]` / `bit,[fb+n]` / `bit,abs` (bit 0-7 of the
//     byte at that address), `[a0]`/`[a1]`/`[a0+n]`/`[a1+n]` (n a bit offset from the address
//     register's bit address)
//   - `jmp` with no size picks .s/.b/.w/.a by distance; `jsr` picks .w or .a; a symbol defined in
//     another object always gets .a. A Jcnd that can't reach its target is an error.
// The address of a label as a value comes from `mova label,reg` (or `dw label`), since a bare label
// is a memory operand.
//
// Supports `org`, `db`, `dw`. `__asmline N` maps the lines after it to C source lines N, N+1, ...
// (`__asmline 0` ends the mapping), so an error inside an asm block names its C line.
//
// Throws std::runtime_error on any assembly error.
std::string assembleM16c(const std::string &asmText);

// The separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`): assembles
// `asmText` (generated with `org 0`) like assembleM16c(), except an undefined symbol becomes a
// relocation instead of an error, and every same-file address field also gets a relocation
// against the reserved pseudo-symbol ".." (this object's linked base).
ObjectFile assembleM16cObject(const std::string &asmText);

std::string assembleM16cDebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols,
                                 bool allowExternal = false);

}  // namespace rcc
