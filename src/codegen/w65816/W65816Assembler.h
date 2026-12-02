#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Distinct from kM6502CoffMachine/kM65C02CoffMachine so a 65816 object can't link against either
// NMOS-6502 or 65C02 code: this backend's codegen runs the chip permanently in native mode with a
// 16-bit accumulator and 16-bit index registers (see W65816Codegen.h), which 6502/65C02 object
// code never expects.
constexpr uint16_t kW65816CoffMachine = 0xD816;

// Entry address for --format=raw: the start of a LoROM cartridge's first bank, mapped at the
// 65816's reset vector (see W65816LinkerFactory.cpp and src/fileformat/snesrom/SnesRomFormat.h).
// Matches kBaseAddress in W65816Codegen.cpp.
constexpr uint32_t kW65816BaseAddress = 0x8000;

// Total WRAM bytes the fixed pseudo-register equates occupy (ptr/ac/bc/cx/dx/sp/fp at 2 bytes
// each, wac/wbc/wtmp/wtmp2 at 8 bytes each - see W65816Codegen.cpp's generate()): the first
// WRAM address a global variable may use, in both W65816Codegen.cpp (non-object/raw mode's own
// `rambase`) and W65816LinkerFactory.cpp (`GenericLinkerConfig::dataBaseAddress`).
constexpr uint32_t kW65816PseudoRegisterBytes = 46;

// Little-endian 16-bit additive patch (GenericLinker.h's RelocKinds::patchAbs16).
constexpr uint16_t kW65816RelocAbs16 = 1;
// One-byte additive patches on the low/high byte of a 16-bit resolved value (`<op>i`/`<op>i_hi`
// immediates carrying a relocatable address - see emitImm16()).
constexpr uint16_t kW65816RelocAbsLo8 = 2;
constexpr uint16_t kW65816RelocAbsHi8 = 3;

// Two-pass assembler for the full WDC 65C816 instruction set (all 256 opcodes: every mnemonic
// from the WDC datasheet's opcode matrix, including PEA/PEI/PER, PHB/PHD/PHK/PHX/PHY,
// PLB/PLD/PLX/PLY, REP/SEP, TCD/TDC/TCS/TSC/TXY/TYX, WDM, XBA, XCE, COP, BRL, JML/JSL, MVN/MVP,
// stack-relative and direct-page-indirect-long addressing, and absolute long addressing). Every
// addressing mode the 65C02 already has (see M65C02Assembler.h, which this dialect otherwise
// follows) keeps that exact same operand syntax; everything new here follows the same
// conventions, extended:
//
//   direct page             lda.z $10         (1-byte operand; plain `lda $10` is absolute)
//   absolute long           lda.l $7e0000     (3-byte operand; `lda.l $7e0000, x` indexes it)
//   16-bit immediate        ldai v            (2 bytes: this backend's codegen always runs with
//                                              the M/X status flags clear - a 16-bit accumulator
//                                              and 16-bit X/Y - so `i` is 16-bit here, unlike
//                                              M65C02Assembler.h's own 8-bit-only `i`)
//   8-bit immediate         ldai8 v           (1 byte: for code that explicitly narrows via
//                                              `sep #$20`/`sep #$10`, e.g. inside a runtime
//                                              routine that must talk to 8-bit hardware registers)
//   stack relative          lda 3, s          (1-byte offset from the S register; "s" is a third
//                                              reserved index-register name, alongside x/y)
//   stack-rel indirect,Y    lda ($10+s), y    (the paren's '+' is this dialect's existing
//                                              zero-page-indexed-indirect convention - see
//                                              M65C02Assembler.cpp's own comment on `(zp+x)` -
//                                              extended here with `s` the same way `x` works)
//   direct-page indirect long       lda [$10]         (this dialect's one use of `[...]`)
//   direct-page indirect long,Y    lda [$10], y
//   absolute indirect long          jml [$7e0000... 2-byte pointer] -> jml [$1234]
//   block move                      mvn 0, 1          (destination bank, source bank - the same
//                                                      order the 65816 itself encodes them in)
//   PC-relative long                brl label / per label  (2-byte signed displacement)
//
// REP/SEP take one plain 8-bit mask operand (their only addressing mode, so no `i`/`i8` suffix is
// needed); BRK/COP/WDM each optionally take one trailing literal signature byte, exactly like
// M65C02Assembler.cpp's own BRK.
//
// Every instruction's size is fixed by its spelling alone (mnemonic suffix and operand shape),
// never by an operand's value - the same invariant M65C02Assembler.cpp documents and relies on
// for its two-pass assembly.
//
// `rambase <addr>` / `label: ram <N>`: a second, independent location counter for this object's
// WRAM reservations, entirely separate from `org`'s code counter and emitting no bytes at all -
// needed because this backend's code (ROM, placed by `org`) and its writable globals/software
// call-stack (WRAM, placed by `rambase`/`ram`) live in two different hardware memory devices at
// two different addresses (see W65816Codegen.h and W65816LinkerFactory.h). Mirrors
// Z80Assembler.cpp's identical `rambase`/`ram` pair exactly: `rambase` sets the counter once, up
// front; each `ram N` line reserves N bytes there and binds its one label to that reservation's
// address, marking it an `ObjSymbol::isData` symbol with `ObjectFile::dataSize` tracking the
// total; `rambase` must stay 0 in a relocatable object (allowExternal) - the linker places the
// real WRAM region via `GenericLinkerConfig::dataBaseAddress` once every object's reservations
// are merged, exactly as Z80CartridgeLinker.cpp already does for z80-sms/coleco/msx.
//
// --format=raw has no relocations; an unresolved symbol is a hard error. --format=coff/elf/
// macho/aout/objraw defer unresolved symbols as relocations instead (see assembleW65816Object()).
//
// Throws std::runtime_error on any assembly error. Inside an asm block (the text between
// `__asmline N` and `__asmline 0` markers) the message names the C source line.
std::string assembleW65816(const std::string &asmText);

// Object-format entry point: like assembleW65816(), but an undefined symbol is deferred as a
// relocation instead of erroring, and every ordinary address reference also gets a relocation
// against the reserved pseudo-symbol ".." (this object's eventual linked base).
ObjectFile assembleW65816Object(const std::string &asmText);

std::string assembleW65816DebugMap(const std::string &asmText, const std::string &sourcePath,
                                    const std::vector<std::pair<std::string, bool>> &symbols,
                                    bool allowExternal = false);

}  // namespace rcc
