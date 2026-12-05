#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom COFF machine ID; no official Z180 machine ID exists. Deliberately not kZ80CoffMachine
// (see Z80Assembler.h): the Z180 object file carries 13 mnemonics the Z80 assembler rejects, so
// GenericLinker::merge()'s machine-type check (GenericLinker.cpp) must never let a z80 and a z180
// object link together as if they were the same target.
constexpr uint16_t kZ180CoffMachine = 0x5A31;  // ASCII "Z1"

// Must match Z180Codegen.cpp's kBaseAddress, so a linked program loads at
// the same address as a single-file `--format=raw` one.
constexpr uint32_t kZ180BaseAddress = 0x8000;

// Only relocation kind needed: every Z180 jump/call is a full 16-bit
// absolute address.
constexpr uint16_t kZ180RelocAbs16 = 1;

// Two-pass, in-process assembler for the Zilog Z180/HD64180's full instruction set: every
// documented Z80 mnemonic (Zilog UM0080, "Z80 CPU User Manual") plus the Z180's own 13 extra
// mnemonics for its on-chip MMU/DMA/timer/serial peripherals - IN0, OUT0, TST, TSTIO, SLP, MLT,
// OTIM, OTIMR, OTDM, OTDMR (Zilog/Hitachi HD64180/Z8018x User Manual) - encoded in the ED page,
// which the Z80 leaves unused for these opcodes.
//
// The Z180 is register- and instruction-compatible with the Z80 (same registers, flags, C ABI,
// addressing), but like the Z80 it implements none of the Z80's *undocumented* opcodes: no
// ixh/ixl/iyh/iyl 8-bit ops, no duplicate ED opcodes, no undocumented SLL. Unlike the Z80
// assembler (Z80Assembler.h), this dialect also has no `in f, [c]`/`out [c], 0` undocumented
// forms. tests/isa/z80.txt lists every inherited Z80 form and its encoding; the 13 Z180 additions
// are covered only by tests/z180_assembler_test.cpp, since they don't exist in the Z80 manifest.
// No macros or conditional assembly. The directives are `org`, `db`, `dw`, `ram` and `rambase`.
//
// `label: ram N` reserves N bytes of RAM for `label` instead of emitting bytes: RAM labels are laid
// out in their own address space, one after another from the address `rambase` set (0 if none).
// In object mode they become `isData` symbols relative to the object's RAM base, the linker's
// GenericLinkerConfig::dataBaseAddress plus whatever earlier objects reserved, and every reference
// to one is relocated against the pseudo-symbol "..d". This target has no `z180-<machine>`
// variant, so in practice every `ram` label is placed from address 0 (see Z180LinkerFactory.h).
//
// Syntax is Zilog's, except that a memory operand is written in brackets: `ld a, [hl]`,
// `ld [ix+5], b`, `ld hl, [label]`, `in a, [254]`, `out [c], a`, `jp [hl]`, `ex [sp], hl`. A whole
// operand in parentheses is rejected, since Zilog syntax would read it as memory. `m` is a
// synonym for `[hl]` in 8-bit register positions. `af'` names the alternate AF (`ex af, af'`).
// Register names are reserved: they can't be labels or appear in a value expression.
//
// An instruction's size is fixed by its mnemonic and operand shapes alone, never by an operand's
// resolved value. Immediates, displacements, port numbers, bit numbers, restart addresses and
// JR/DJNZ distances are range-checked; in object mode a byte-sized field can't hold a relocatable
// address, and JR/DJNZ must target a label in the same object.
//
// `__asmline N` maps the following lines to C source lines N, N+1, ... (`__asmline 0` ends the
// mapping), so an error inside an `asm { }` block names its C line and quotes the statement.
//
// Throws std::runtime_error on any assembly error.
std::string assembleZ180(const std::string &asmText);

// Entry point for separate compilation (--format=coff/elf/macho/aout).
// Assembles like assembleZ180(), except an undefined symbol becomes a
// relocation instead of a hard error, and every address reference also
// gets a relocation against the reserved pseudo-symbol ".." (this
// object's eventual linked base), since labels here resolve relative to
// `org 0` until a linker adds that base in.
ObjectFile assembleZ180Object(const std::string &asmText);

// Assembles `asmText` (a whole-program `--format=raw` compile, not a real
// separate-compilation object - see Backend::debugMap()'s own comment on
// why) and returns a plain-text FILE/SYM/LINE debug map - see
// Pdp7Assembler.h's own comment on assemblePdp7DebugMap() for the shared
// format and the exact-symbol-list `symbols` parameter.
std::string assembleZ180DebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
