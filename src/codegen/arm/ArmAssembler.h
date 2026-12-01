#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom, non-registered COFF/object-format machine ID for this project's
// ARM A32 dialect, checked by ArmLinkerFactory.cpp against `--target=armv7a`.
constexpr uint16_t kArmCoffMachine = 0xA032;

// Where the whole program loads and starts running for `--format=raw`,
// and the base ArmLinkerFactory.cpp's sequential object layout starts from.
constexpr uint32_t kArmBaseAddress = 0x1000u;

// This dialect's three relocation kinds, patched by
// ../../linker/factory/ArmLinkerFactory.cpp:
//   Rel24    - `B`/`BL`/`BLX`'s 24-bit PC-relative branch field.
//   MovWLo   - `MOVW`'s low 16 bits of a full address.
//   MovTHi   - `MOVT`'s high 16 bits of a full address.
constexpr uint16_t kArmRelocRel24 = 1;
constexpr uint16_t kArmRelocMovWLo = 2;
constexpr uint16_t kArmRelocMovTHi = 3;

// An in-process two-pass assembler for the ARMv7-A A32 instruction set
// (ARM state only, not Thumb), including the Security, Multiprocessing,
// Virtualization and integer-divide extensions of a Cortex-A15-class core.
// VFP/Advanced SIMD are not modeled: the generic coprocessor instructions
// reject coprocessors p10/p11.
//
// Parses via the shared grammar ../../../grammar/rccasm/RccAsm.g4, so the
// syntax is ARM UAL with these spellings, all forced by that grammar (and,
// for braces, by C's `asm { }` block ending at the first `}`):
//   UAL                           this dialect
//   #imm                          imm
//   rm, lsl #n / rm, lsl rs       rm, lsl n / rm, lsl rs
//   [rn, #-imm]                   [rn-imm]
//   [rn, -rm, lsl #n]             [rn-rm lsl n]
//   [rn, #imm]!                   wb [rn+imm]
//   [rn], #imm / [rn], -rm        [rn], imm / [rn], -rm
//   ldm rn!, {r0, r4-r6}^         ldm wb rn, r0, r4-r6, user
//   push {r4-r11, lr}             push r4-r11, lr
//   ldc p1, c2, [rn], {opt}       ldc p1, c2, [rn], option opt
// Mnemonics take UAL suffix order: base, then `s`, then the condition
// (`addseq`). `mov rd, imm` falls back to `MOVW` for a 16-bit value that
// isn't a rotated 8-bit constant; `adr` and a bare-label `ldr`/`ldrh`/
// `ldrd`/`pld`/`ldc` operand are PC-relative. `movw`/`movt` with a label
// operand take that address's low/high 16 bits. The code generator's own
// `ldind`/`stind` (and `b`/`h`/`sb`/`sh` variants) take `addrReg, reg` and
// encode the zero-offset LDR/STR family.
//
// Throws std::runtime_error on any assembly error; inside an `asm { }`
// block (`__asmline N` markers) the message names the C source line.
std::string assembleArm(const std::string &asmText);

// The separate-compilation entry point (`--format=coff`/`elf`/`macho`/
// `aout`): assembles `asmText` (generated with `org 0`) like assembleArm()
// does, except an undefined symbol is deferred as a relocation instead of
// a hard error, and every absolute-address reference - even to a label
// defined in this same file - also gets a relocation against the
// reserved pseudo-symbol ".." (this text's labels resolve to "offset
// from org 0" until that base is added). Returns the format-neutral
// ObjectFile a codegen backend builds once per compile.
ObjectFile assembleArmObject(const std::string &asmText);


std::string assembleArmDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
