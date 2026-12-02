#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom COFF machine ID; no official SM83 machine ID exists.
constexpr uint16_t kSM83CoffMachine = 0x6762;  // ASCII "gb"

// Must match SM83Codegen.cpp's kBaseAddress, so a linked program loads at the same address as a
// single-file `--format=raw` one.
constexpr uint32_t kSM83BaseAddress = 0x0000;

// Only relocation kind needed: every SM83 jump/call is a full 16-bit absolute address.
constexpr uint16_t kSM83RelocAbs16 = 1;

// Two-pass, in-process assembler for the Sharp SM83 (the Game Boy's CPU - Pan Docs, "CPU
// Instruction Set" and "CPU Comparison with Z80" are the public references this follows). SM83 is
// a Z80 variant, not object-code compatible with it: see SM83Codegen.h's own header comment for
// the full list of what it drops and adds relative to Z80Assembler.h, which this mirrors in
// structure. tests/sm83_assembler_test.cpp checks every mnemonic's exact encoding. No macros or
// conditional assembly. The directives are `org`, `db`, `dw`, `ram` and `rambase`, identical to
// Z80Assembler.h's own (see its header comment for what they mean) - RAM labels are how
// `--target=sm83-gameboy` keeps writable globals in Work RAM while code and constants stay in the
// cartridge ROM image.
//
// Syntax is Zilog-style like Z80Assembler.h: a memory operand is written in brackets, e.g.
// `ld a, [hl]`, `ld [de], a`, `ld hl, [label]` is NOT valid (see below). `m` is a synonym for
// `[hl]` in 8-bit register positions. Register names are reserved: they can't be labels or appear
// in a value expression.
//
// What SM83 drops from the Z80 (attempting one of these mnemonics/operand forms fails with an
// explanatory error, not silent acceptance):
//  - IX/IY and their undocumented halves, and every indexed ((ix+d)/(iy+d)) addressing mode.
//  - The shadow register set: EXX, EX AF,AF'. EX DE,HL and EX (SP),HL don't exist either.
//  - The I/R registers: LD A,I / LD A,R / LD I,A / LD R,A.
//  - IN/OUT and every I/O-port form - there are no I/O ports, only memory-mapped registers.
//  - Every ED-prefixed instruction: NEG, RLD, RRD, IM 0/1/2, RETN, and the LDI/LDIR/LDD/LDDR/
//    CPI/CPIR/CPD/CPDR/INI/INIR/IND/INDR/OUTI/OTIR/OUTD/OTDR block-transfer group. SM83 has no
//    0xED prefix at all - RETI is a plain one-byte opcode (0xD9, the slot EXX occupies on Z80).
//  - DJNZ, and the SLL/SL1 undocumented shift (its opcode slot is SWAP, a different instruction
//    with different semantics - see below).
//  - Four of the eight Z80 flow conditions: PO, PE, P, M don't exist (SM83's F register has only
//    Z, N, H, C), so JP/CALL/RET only take NZ, Z, NC, C. JR/conditional JR already had just those
//    four on the Z80 too.
//  - `LD rr,(nn)`/`LD (nn),rr` for any pair at all, including HL: SM83 repurposes the Z80 opcodes
//    for `LD HL,(nn)` (0x2A) and `LD (nn),HL` (0x22) as the auto-increment forms below, and has no
//    ED-prefixed equivalent for BC/DE/SP. The one surviving direct-memory form other than
//    `LD A,(nn)`/`LD (nn),A` is `LD (nn),SP` (store only - there's no load-SP-from-memory).
//
// What SM83 adds that the Z80 doesn't have:
//  - `ld a, [hli]` / `ld a, [hld]` / `ld [hli], a` / `ld [hld], a`: the auto-increment/decrement
//    forms at opcodes 0x2A/0x3A/0x22/0x32 (the Z80 opcodes `LD HL,(nn)`/`LD A,(nn)`/`LD
//    (nn),HL`/`LD (nn),A` occupied). `hli`/`hld` are reserved pseudo-register names valid only as
//    the single bracketed operand of a `ld` into/out of `a`.
//  - `ldh a, [n]` / `ldh [n], a` (0xF0/0xE0, n a byte) and `ldh a, [c]` / `ldh [c], a` (0xF2/0xE2):
//    high-RAM/IO access, each exactly `ld a, [0xFF00+n]`/`ld a, [0xFF00+c]` in effect.
//  - `ld [nn], sp` (0x08): stores SP to a fixed 16-bit address - the Z80 has no equivalent at all.
//  - `add sp, e` (0xE8) and `ld hl, sp+e` / `ld hl, sp-e` (0xF8): e is a signed byte.
//  - `stop` (0x10, followed by a reserved zero byte - Pan Docs' own documented encoding).
//  - `swap r` / `swap [hl]` (the CB 0x30-0x37 block, the Z80's undocumented SLL's slot): swaps a
//    byte's two nibbles.
//
// An instruction's size is fixed by its mnemonic and operand shapes alone, never by an operand's
// resolved value. Immediates, displacements, and JR's distance are range-checked; in object mode
// a byte-sized field can't hold a relocatable address, and JR must target a label in the same
// object.
//
// `__asmline N` maps the following lines to C source lines N, N+1, ... (`__asmline 0` ends the
// mapping), so an error inside an `asm { }` block names its C line and quotes the statement.
//
// Throws std::runtime_error on any assembly error.
std::string assembleSM83(const std::string &asmText);

// Entry point for separate compilation (--format=coff/elf/macho/aout).
// Assembles like assembleSM83(), except an undefined symbol becomes a
// relocation instead of a hard error, and every address reference also
// gets a relocation against the reserved pseudo-symbol ".." (this
// object's eventual linked base), since labels here resolve relative to
// `org 0` until a linker adds that base in.
ObjectFile assembleSM83Object(const std::string &asmText);

// Assembles `asmText` (a whole-program `--format=raw` compile, not a real
// separate-compilation object - see Backend::debugMap()'s own comment on
// why) and returns a plain-text FILE/SYM/LINE debug map - see
// Pdp7Assembler.h's own comment on assemblePdp7DebugMap() for the shared
// format and the exact-symbol-list `symbols` parameter.
std::string assembleSM83DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

}  // namespace rcc
