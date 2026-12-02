#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom COFF machine ID for this dialect; low byte names ARMv7-M, shared by
// the cortex-m3/m4/m7/cortex-m33 target names since they emit identical code (cortex-m33 is
// ARMv8-M Mainline, whose non-secure Thumb/Thumb-2 instruction set is this same ARMv7-M set -
// see ArmMCodegen.h's own comment on what's deliberately not modeled).
constexpr uint16_t kArmMCoffMachine = 0xA007;

// Load address for a linked whole program; matches kBaseAddress used by the
// --format=raw entry sequence so linked and single-file programs behave alike.
constexpr uint32_t kArmMBaseAddress = 0x1000u;

// Relocation kinds, only fired when a branch/address target is undefined locally:
//   MovWLo/MovTHi - low/high 16 bits of an address, split across MOVW/MOVT's
//                   non-contiguous imm4:i:imm3:imm8 fields.
//   Branch        - BL/B.W's PC-relative field, scrambled via Thumb-2's
//                   S:I1:I2:imm10:imm11 (J1/J2) encoding.
constexpr uint16_t kArmMRelocMovWLo = 1;
constexpr uint16_t kArmMRelocMovTHi = 2;
constexpr uint16_t kArmMRelocBranch = 3;

// An in-process two-pass assembler for the ARMv7-M Thumb/Thumb-2 instruction
// set (Cortex-M3 class): every 16-bit and 32-bit ARMv7-M encoding, including
// hardware divide, the exclusive-access and table-branch instructions, the
// M-profile MRS/MSR special registers, CPS, barriers, hints, and the generic
// coprocessor instructions. The ARMv7E-M DSP extension and the floating-point
// extension (coprocessors p10/p11, every V* mnemonic) are not modeled and are
// rejected by name.
//
// Parses via the shared grammar ../../../grammar/rccasm/RccAsm.g4, so the
// syntax is ARM UAL with these spellings, forced by that grammar and by C's
// `asm { }` block ending at the first `}`:
//   UAL                           this dialect
//   #imm                          imm
//   rm, lsl #n                    rm, lsl n
//   [rn, #-imm]                   [rn-imm]
//   [rn, rm, lsl #n]              [rn+rm lsl n]
//   [rn, #imm]!                   wb [rn+imm]
//   [rn], #imm                    [rn], imm
//   ldm rn!, {r0, r4-r6}          ldm wb rn, r0, r4-r6
//   push {r4-r7, lr}              push r4-r7, lr
//   ldc p1, c2, [rn], {opt}       ldc p1, c2, [rn], option opt
// Mnemonics take UAL suffix order (base, `s`, condition, then `.w`/`.n`).
// Without a `.w`/`.n` qualifier the 16-bit encoding is chosen whenever it
// exists for the operands, following the UAL rule that a 16-bit
// data-processing instruction sets the flags outside an IT block and leaves
// them alone inside one. A condition suffix is required on every instruction
// inside an IT block and allowed outside one only on `b`. Label-relative forms
// (b, bcc, cbz, adr, ldr-literal) start 16-bit and widen when the target is out
// of range or external. `mov rd, imm` falls back to MOVW for a 16-bit value;
// `movw`/`movt` with a label take that address's low/high 16 bits.
//
// Throws std::runtime_error on any assembly error; inside an `asm { }` block
// (`__asmline N` markers) the message names the C source line.
std::string assembleArmM(const std::string &asmText);

// Separate-compilation entry point: like assembleArmM(), but an undefined
// symbol becomes a relocation instead of a hard error. Every MOVW/MOVT
// address reference also gets a relocation against the reserved pseudo-
// symbol ".." to add the object's load-base offset, since labels resolve
// only to "offset from org 0" until linked. A BL/B.W branch is already a
// correct PC-relative reference regardless of load base, so it gets a
// relocation only when its target is undefined in this file.
ObjectFile assembleArmMObject(const std::string &asmText);


std::string assembleArmMDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

// What another ARMv7-M target changes about this assembler (see STM32Assembler.h).
//
// `separateRam` adds a second address space for RAM, which holds no image bytes: `ramorg addr`
// switches labels to it, `ram n` reserves n bytes there, and `org` switches back to the flash
// image. Instructions and `dw`/`dh`/`db` are only allowed in flash, `ram` only in RAM, and a
// branch target must be a flash label. In object mode a RAM label becomes an `isData` symbol
// (its offset from the `ramorg` address, sized by ObjectFile::dataSize) and a reference to one is
// relocated against the reserved pseudo-symbol "..d" instead of "..".
//
// `relocateWords` gives `dw` with an address operand an absolute 32-bit relocation of kind
// `relocAbs32` in object mode; without it such a `dw` keeps the address it assembled to.
struct ArmMDialect {
    uint16_t machineType = kArmMCoffMachine;
    uint16_t relocMovWLo = kArmMRelocMovWLo;
    uint16_t relocMovTHi = kArmMRelocMovTHi;
    uint16_t relocBranch = kArmMRelocBranch;
    uint16_t relocAbs32 = 0;
    bool relocateWords = false;
    bool separateRam = false;
};

std::string assembleArmM(const std::string &asmText, const ArmMDialect &dialect);
ObjectFile assembleArmMObject(const std::string &asmText, const ArmMDialect &dialect);
std::string assembleArmMDebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal,
                                 const ArmMDialect &dialect);

}  // namespace rcc
