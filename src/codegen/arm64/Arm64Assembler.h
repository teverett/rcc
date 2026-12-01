#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom, non-registered COFF/object-format machine ID for this project's
// AArch64 dialect, checked by Arm64LinkerFactory.cpp against `--target=armv8a`.
constexpr uint16_t kArm64CoffMachine = 0xAA64;

// Where the whole program loads and starts running for `--format=raw`,
// and the base Arm64LinkerFactory.cpp's sequential object layout starts from.
constexpr uint64_t kArm64BaseAddress = 0x40080000ull;

// This dialect's three relocation kinds, patched by Arm64LinkerFactory.cpp:
//   Rel26  - `b`/`bl`'s 26-bit word-granularity PC-relative branch field.
//   MovZLo - `movz`'s 16-bit immediate: the low 16 bits of a full address.
//   MovKHi - `movk`'s 16-bit immediate: the high 16 bits.
constexpr uint16_t kArm64RelocRel26 = 1;
constexpr uint16_t kArm64RelocMovZLo = 2;
constexpr uint16_t kArm64RelocMovKHi = 3;
constexpr uint16_t kArm64DarwinMachine = 0xAA65;
constexpr uint16_t kArm64DarwinRelocBranch26 = 4;
constexpr uint16_t kArm64DarwinRelocPage21 = 5;
constexpr uint16_t kArm64DarwinRelocPageoff12 = 6;

// An in-process two-pass assembler for the ARMv8.0-A A64 integer instruction set (with the
// optional CRC32 instructions of a Cortex-A53-class core). Floating point, Advanced SIMD and
// the ARMv8.1+ extensions (LSE atomics and later) are rejected.
//
// Parses via the shared grammar ../../../grammar/rccasm/RccAsm.g4, so the syntax is A64 with
// these spellings, all forced by that grammar:
//   A64                              this dialect
//   #imm                             imm
//   rm, lsl #n / rm, uxtw #n         rm, lsl n / rm, uxtw n
//   [xn, #imm] / [xn, #-imm]         [xn+imm] / [xn-imm]
//   [xn, xm, lsl #3] / [xn, wm, sxtw] [xn+xm lsl 3] / [xn+wm sxtw]
//   [xn, #imm]!                      wb [xn+imm]
//   [xn], #imm                       [xn], imm
//   cond, barrier, prfop, sysreg     bare names (eq, ish, pldl1keep, tpidr_el0)
// Registers are w0-w30/x0-x30, wzr/xzr, wsp/sp, fp (x29) and lr (x30); the destination's
// width selects the 32- or 64-bit form. `add`/`sub` with an immediate pick the `lsl 12` form
// (or the opposite operation for a negative value) when needed; `ldr`/`str` with an offset that
// has no scaled encoding use the unscaled (LDUR/STUR) form; `mov rd, imm` becomes MOVZ, MOVN or
// a bitmask ORR. A label operand of `movz`/`movk` stands for the 16-bit chunk of its address the
// shift selects; a bare-label `ldr`/`ldrsw`/`prfm` operand is PC-relative. The code generator's
// own `ldind`/`stind` (and `b`/`h`/`sb`/`sh` variants) take `xn, rt` and encode a zero-offset
// LDR/STR; `addlo xd, xn, sym` adds the low 12 bits of `sym`'s address.
//
// Throws std::runtime_error on any assembly error; inside an `asm { }` block (`__asmline N`
// markers) the message names the C source line.
std::string assembleArm64(const std::string &asmText);

// The separate-compilation entry point (`--format=coff`/`elf`/`macho`/
// `aout`): assembles `asmText` (generated with `org 0`) like
// assembleArm64() does, except an undefined symbol is deferred as a
// relocation instead of a hard error, and every absolute-address
// reference - even to a label defined in this same file - also gets a
// relocation against the reserved pseudo-symbol ".." (this text's labels
// resolve to "offset from org 0" until that base is added). Returns the
// format-neutral ObjectFile a codegen backend builds once per compile.
ObjectFile assembleArm64Object(const std::string &asmText, bool darwinHosted = false);


std::string assembleArm64DebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
