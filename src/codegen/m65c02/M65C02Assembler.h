#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Distinct from kM6502CoffMachine (0x6502) so a 65C02 object can't link with an NMOS 6502
// object: this backend emits CMOS-only opcodes (STZ, BRA).
constexpr uint16_t kM65C02CoffMachine = 0xC502;

// Entry address for --format=raw; matches kBaseAddress in
// M65C02Codegen.cpp so a linked program behaves like a single-file one.
constexpr uint32_t kM65C02BaseAddress = 0x0600;

// Little-endian 16-bit additive patch (GenericLinker.h's RelocKinds::patchAbs16).
// The fixed zero-page pseudo-registers (ptr/ac/bc/cx/dx) are bound via
// equates to fixed compile-time constants, so references to them never
// need relocation.
constexpr uint16_t kM65C02RelocAbs16 = 1;

// One-byte additive patches on the low/high byte of a 16-bit address (`ldai`/`ldai_hi`,
// `dblo`/`dbhi`); implemented as local patch functions in M65C02LinkerFactory.cpp.
constexpr uint16_t kM65C02RelocAbsLo8 = 2;
constexpr uint16_t kM65C02RelocAbsHi8 = 3;

// Two-pass assembler for the full WDC W65C02S instruction set (212 opcodes, including
// RMB/SMB/BBR/BBS, WAI and STP). Addressing modes, all within the shared rccasm grammar:
//
//   implied/accumulator   tax, inc, inc a, asl
//   immediate             ldai v (low byte of v), ldai_hi v (high byte); likewise every
//                         instruction with an immediate form: adci, andi, biti, cmpi, cpxi, ...
//   absolute / indexed    lda addr, lda addr, x, lda addr, y
//   zero page / indexed   lda.z zp, lda.z zp, x, ldx.z zp, y
//   (zp), (zp,X), (zp),Y  lda (zp), lda (zp+x), lda (zp), y
//   (abs), (abs,X)        jmp (addr), jmp (addr+x)
//   relative              beq label, bbr3 zp, label
//
// `ldaind`/`staind` ((zp),Y), `jmpi` (JMP (abs)) and `stzp` (STZ zp) are kept as aliases, so
// the M6502Assembler.cpp dialect assembles unchanged. a, x and y are reserved register names.
// Every instruction's size follows from its spelling, never from an operand's value.
//
// --format=raw has no relocations; an unresolved symbol is a hard error.
// --format=coff/elf/macho/aout/objraw defer unresolved symbols as relocations instead (see
// assembleM65C02Object() below).
//
// Throws std::runtime_error on any assembly error. Inside an asm block (the text between
// `__asmline N` and `__asmline 0` markers) the message names the C source line.
std::string assembleM65C02(const std::string &asmText);

// Object-format entry point: like assembleM65C02(), but an undefined symbol
// is deferred as a relocation instead of erroring, and every ordinary
// address reference also gets a relocation against the reserved
// pseudo-symbol ".." (this object's eventual linked base).
ObjectFile assembleM65C02Object(const std::string &asmText);


std::string assembleM65C02DebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
