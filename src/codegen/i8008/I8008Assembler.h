#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom machine ID (no real one exists for the 8008) used by I8008LinkerFactory.cpp to check a linked object's target.
constexpr uint16_t kI8008CoffMachine = 0x8008;

// Base address for both whole-program and object-mode compiles (`org 0`); not a hardware reset-vector requirement.
constexpr uint32_t kI8008BaseAddress = 0;

// The fixed RAM map I8008Codegen.cpp's generated code and I8008LinkerFactory.cpp's entry sequence share. The
// 8008's address space tops out at 16KB (14-bit addresses). Fixed memory cells (`ac`/`bc`/.../`fpsp`) are pinned
// to known addresses via the assembler's `name = expr` equates, so the test harness's Python 8008 emulator can read
// results by fixed address without parsing symbols. Anchored below the top of memory (not above 0) since everything
// from here up stays a small fixed size regardless of program size, leaving the rest of the address space free for
// generated code and globals.
constexpr uint32_t kI8008MemTop = 0x4000;
constexpr uint32_t kI8008PseudoBase = kI8008MemTop - 0x400;
// `wac`/`wbc`/`wtmp`/`wtmp2`: the wide (`long`/`long long`) value buffers, 8 bytes each, after the other fixed
// pseudo-registers (18 bytes total).
constexpr uint32_t kI8008WideBase = kI8008PseudoBase + 18;
// Capacity of the subexpression-save stack (`sp`): a fixed limit with no overflow check.
constexpr int kI8008StackSize = 32;
constexpr uint32_t kI8008StackBase = kI8008WideBase + 32;
// Capacity of the frame-pointer chain (`fpsp`): bounded in practice by the 8008's 7-level hardware call-nesting
// limit, with no overflow check of its own.
constexpr int kI8008FpStackCapacity = 16;
constexpr uint32_t kI8008FpStackBase = kI8008StackBase + kI8008StackSize * 2;
// Where the per-call Local/Param frame bump allocator (`fnext`/`fp`) starts claiming words from.
constexpr uint32_t kI8008FrameBase = kI8008FpStackBase + kI8008FpStackCapacity * 2;

// `jmp`/`cal` take a full 16-bit absolute target (kI8008RelocAbs16); since the 8008 has no 16-bit immediate load,
// pointAt()'s `mvihi`/`mvilo` pair loads a named cell's address one byte at a time, needing its own Lo/Hi relocations.
constexpr uint16_t kI8008RelocAbs16 = 1;
constexpr uint16_t kI8008RelocAbs16Lo = 2;
constexpr uint16_t kI8008RelocAbs16Hi = 3;

// In-process two-pass assembler for the whole Intel 8008 instruction set, in two spellings that can be mixed
// freely: Intel's original MCS-8 mnemonics (`lab`, `lmi 5`, `inb`, `adm`, `ndi 0x0f`, `jfc L`, `ctz L`, `rfp`,
// `inp 3`, `out 9`, `rst 7`, `hlt`) and 8080-style ones (`mov a, b`, `mvi m, 5`, `inr b`, `add m`, `ani 0x0f`,
// `jnc L`, `cz L`, `rpo`, `in 3`, `call L`, plus `and`/`xor`/`or` for ana/xra/ora). tests/isa/i8008.txt lists every
// accepted form and its encoding. Register codes are the 8008's own: a=0,b=1,c=2,d=3,e=4,h=5,l=6,m=7 (memory at
// H,L). An 8-bit immediate is a constant in -128..255; `mvilo r, expr`/`mvihi r, expr` load the low/high byte of a
// 16-bit expression such as an address. Jump/call targets must lie in the 14-bit address space; `inp` takes ports
// 0-7 and `out` ports 8-31 (the 5-bit field the instruction encodes); `rst` takes a vector number 0-7 or its
// address 0/8/.../56. `nop` is `lab`'s sibling `laa` (0xc0); `hlt` emits 0x00.
//
// No macros or conditional assembly. Supports `name = expr` equates, `org`, `db`, `dw`.
// `__asmline N` maps the lines after it to C source lines N, N+1, ... (`__asmline 0` ends the mapping), so an error
// inside an asm block names its C line. Every instruction's size is fixed by its mnemonic alone. Throws
// std::runtime_error on any assembly error.
std::string assembleI8008(const std::string &asmText);

// Separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`); mirrors
// ../z80/Z80Assembler.h's assembleZ80Object contract (undefined symbols become relocations, local addresses also
// relocated against the reserved pseudo-symbol ".."). The `name = expr` equates are compile-time constants in every
// object, so they never need a `..` relocation.
ObjectFile assembleI8008Object(const std::string &asmText);


std::string assembleI8008DebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
