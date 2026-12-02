#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom COFF machine ID; no official Z80 machine ID exists.
constexpr uint16_t kZ80CoffMachine = 0x5A38;  // ASCII "Z8"

// Must match Z80Codegen.cpp's kBaseAddress, so a linked program loads at
// the same address as a single-file `--format=raw` one.
constexpr uint32_t kZ80BaseAddress = 0x8000;

// Only relocation kind needed: every Z80 jump/call is a full 16-bit
// absolute address.
constexpr uint16_t kZ80RelocAbs16 = 1;

// Two-pass, in-process assembler for the Zilog Z80's full documented instruction set (Zilog
// UM0080, "Z80 CPU User Manual"), plus the undocumented index-register halves (ixh, ixl, iyh,
// iyl), SLL, IN F,(C) and OUT (C),0. tests/isa/z80.txt lists every form and its encoding. No
// macros or conditional assembly. The directives are `org`, `db`, `dw`, `ram` and `rambase`.
//
// `label: ram N` reserves N bytes of RAM for `label` instead of emitting bytes: RAM labels are laid
// out in their own address space, one after another from the address `rambase` set (0 if none).
// In object mode they become `isData` symbols relative to the object's RAM base, the linker's
// GenericLinkerConfig::dataBaseAddress plus whatever earlier objects reserved, and every reference
// to one is relocated against the pseudo-symbol "..d". This is how a target whose program sits in
// ROM (`--target=z80-coleco`) keeps its writable globals and scratch cells in RAM; only that
// target's linker sets a RAM base, so every other Z80 linker places `ram` labels from address 0.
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
std::string assembleZ80(const std::string &asmText);

// Entry point for separate compilation (--format=coff/elf/macho/aout).
// Assembles like assembleZ80(), except an undefined symbol becomes a
// relocation instead of a hard error, and every address reference also
// gets a relocation against the reserved pseudo-symbol ".." (this
// object's eventual linked base), since labels here resolve relative to
// `org 0` until a linker adds that base in.
ObjectFile assembleZ80Object(const std::string &asmText);

// Assembles `asmText` (a whole-program `--format=raw` compile, not a real
// separate-compilation object - see Backend::debugMap()'s own comment on
// why) and returns a plain-text FILE/SYM/LINE debug map - see
// Pdp7Assembler.h's own comment on assemblePdp7DebugMap() for the shared
// format and the exact-symbol-list `symbols` parameter.
std::string assembleZ80DebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
