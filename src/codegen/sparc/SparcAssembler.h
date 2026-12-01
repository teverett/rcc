#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Ad-hoc COFF machine ID for this dialect, ASCII "SP" (no real SPARC COFF ID exists).
constexpr uint16_t kSparcCoffMachine = 0x5350;

// Load/entry address for a linked whole program; must match SparcCodegen.cpp's kBaseAddress.
constexpr uint32_t kSparcBaseAddress = 0x00004000u;

// Local relocation kinds: sethi/%lo's split address and call's 30-bit PC-relative field
// aren't plain additive patches, so they aren't shared via GenericLinker.h's RelocKinds.
//
// kSparcRelocHi/kSparcRelocLo: upper 22 / lower 10 bits of an address, from a
// `sethi %hi(sym),rd` immediately followed by an instruction taking `%lo(sym)` (the assembler
// requires that pairing in an object file) so the linker's Hi patch can find its paired Lo
// site at +4. The linker's own base/symbol correction, added to each field separately, can
// carry from the 10-bit Lo field into the 22-bit Hi field.
constexpr uint16_t kSparcRelocHi = 1;
constexpr uint16_t kSparcRelocLo = 2;
// kSparcRelocCall: call's 30-bit word-aligned PC-relative field, holding any constant offset
// from the symbol. A call to a label in this same object needs no relocation.
constexpr uint16_t kSparcRelocCall = 3;
// kSparcRelocAbs32: a plain 32-bit data word (a `dw` line), patched as an ordinary add.
constexpr uint16_t kSparcRelocAbs32 = 4;

// Two-pass big-endian assembler for the SPARC V8 integer and floating-point instruction set
// (The SPARC Architecture Manual, Version 8, Appendix B), including the V8 multiply/divide
// instructions, plus the manual's synthetic instructions (Appendix A); tests/isa/sparc.txt
// lists every form. Coprocessor instructions and SPARC V9 instructions are rejected.
//
// Syntax follows the manual: registers are `%r0`-`%r31`, `%g0`-`%g7`, `%o0`-`%o7`, `%l0`-`%l7`,
// `%i0`-`%i7`, `%sp`, `%fp`, `%f0`-`%f31`, `%y`, `%psr`, `%wim`, `%tbr`, `%asr16`-`%asr31`,
// `%fsr`, `%fq`; memory operands are `[address]`; `%hi(expr)`/`%lo(expr)` split an address;
// `b<cc>,a` sets the annul bit. Where the shared grammar differs: comments start with `;`, and
// an alternate-space access writes its ASI as a separate operand (`lda [%o1+%o2],asi,rd`,
// `sta rd,[%o1],asi`). The codegen dialect adds bare register names (`g0` = %g0, `t0`-`t2` =
// %o0-%o2, `fp` = %o3, `sp` = %o6, `lr` = %o7, `t3`-`t6` = %l0-%l3; note `fp` here is not
// `%fp`) and `ldind`/`ldindb`/`ldindsb`/`ldindh`/`ldindsh base,rd[,disp]` (LD/LDUB/LDSB/LDUH/
// LDSH) and `stind`/`stindb`/`stindh base,rd[,disp]` (ST/STB/STH). `align N` pads with zero
// bytes to an N-byte boundary; an instruction, `dh` or `dw` at a misaligned address is an error.
//
// Delay slots are not filled or reordered: the word after a delayed control transfer (Bicc,
// FBfcc, CALL, JMPL, RETT and the synthetic jmp/ret/retl) is always its delay slot, and a
// transfer placed in another's delay slot (a DCTI couple) is rejected. Register-write hazards
// such as the three-instruction delay after `wr` are the writer's responsibility.
//
// Throws std::runtime_error on any assembly error; an error inside an `asm { }` block names
// its C source line.
std::string assembleSparc(const std::string &asmText);

// The separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`): assembles
// `asmText` (generated at `org 0`) like assembleSparc(), except an undefined symbol
// defers as a relocation instead of erroring, and every `%hi`/`%lo`/`dw` address reference -
// even to a label in this same file - also relocates against the reserved pseudo-symbol
// ".." (every label resolves only to "offset from org 0" until that base is added). A
// `call` or branch to a label in this file needs no such relocation; a branch to another
// object is an error. Returns the format-neutral ObjectFile a codegen backend builds once
// per compile.
ObjectFile assembleSparcObject(const std::string &asmText);


std::string assembleSparcDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
