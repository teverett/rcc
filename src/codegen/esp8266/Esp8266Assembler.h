#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This dialect's own machine ID; not a registered COFF value. ASCII "E8".
constexpr uint16_t kEsp8266CoffMachine = 0x4538;

// IRAM: code, the literal pool and every flash-side copy of a global's initializer live here -
// the ESP8266's own 32KB instruction-RAM region (eagle.app.v6.ld's `iram1_0_seg`). Reset enters
// at the very first instruction; there's no real SPI-flash-cache-mapped execution or SDK
// bootstrap here (see Esp8266LinkerFactory.h).
constexpr uint32_t kEsp8266IRamBase = 0x40100000u;
constexpr uint32_t kEsp8266IRamSize = 0x8000u;

// DRAM: every global lives here, reserved with `ram n` after `ramorg` - the ESP8266's own 80KB
// data-RAM region (eagle.app.v6.ld's `dram0_0_seg`). Its power-on content is undefined, so the
// entry sequence zeroes it and copies every nonzero initializer in before calling `main` (see
// Esp8266LinkerFactory.h) - DRAM itself never appears in a linked image's own bytes.
constexpr uint32_t kEsp8266DRamBase = 0x3FFE8000u;
constexpr uint32_t kEsp8266DRamSize = 0x14000u;
// Initial `a1` (software stack pointer convention - Xtensa has no hardware SP): top of DRAM,
// growing down.
constexpr uint32_t kEsp8266InitialSP = kEsp8266DRamBase + kEsp8266DRamSize;

// Relocation kinds patched by Esp8266LinkerFactory.cpp:
//   Abs32Flash - a literal-pool `dw` word holding an IRAM-space address (a function's entry, or
//                another literal-pool slot's own label - never actually cross-object in
//                practice, but handled like any other `dw`).
//   Abs32Ram   - a literal-pool `dw` word holding a DRAM-space address (a global's address).
//   Call0      - `call0`'s 18-bit, 4-aligned PC-relative offset to a function in another object.
constexpr uint16_t kEsp8266RelocAbs32Flash = 0;
constexpr uint16_t kEsp8266RelocAbs32Ram = 1;
constexpr uint16_t kEsp8266RelocCall0 = 2;

// Prefix of the routine an object that defines initialized globals gets under separate
// compilation; the linker's entry sequence calls every one of them before `main` - see
// STM32Assembler.h's own identical convention, which this mirrors.
inline const std::string kEsp8266InitPrefix = "fn___rcc_init_";

// Two-pass assembler for the Xtensa LX106 core (the ESP8266's CPU), call0 ABI, little-endian:
// no register-windowing option (XCHAL_HAVE_WINDOWED=0, confirmed from the real lx106 core-isa.h
// and Espressif's own ESP8266 binutils overlay - see docs/platforms.md), so there is no
// ENTRY/CALL4/CALL8/CALL12/RETW at all, only CALL0/CALLX0/RET. Implements every instruction the
// lx106 config's own opcode table (xtensa-modules.c) defines: the full base RRR ALU group
// (ADD/ADDX2/4/8/SUB/SUBX2/4/8/AND/OR/XOR/NEG/ABS/MOVEQZ/MOVNEZ/MOVLTZ/MOVGEZ/SSR/SSL/SSA8B/
// SSA8L/SSAI/NSA/NSAU/SRC/SRL/SLL/SRA/SLLI/SRAI/SRLI/EXTUI), the confirmed MUL32/MUL16 option
// (MULL/MUL16U/MUL16S - lx106 has hardware multiply but no hardware divide), every load/store
// (L8UI/L16UI/L16SI/L32I/S8I/S16I/S32I plus the 16-bit density L32I.N/S32I.N), every branch
// (register-compare, zero-compare, immediate-compare with the real b4const/b4constu tables, and
// the bit-test BBC/BBCI/BBS/BBSI), J/CALL0/CALLX0/JX/RET, L32R (with this dialect's own backward-
// only literal-pool convention - see loadAddress()/litPool_ in Esp8266Codegen.cpp), MOVI/ADDI/
// ADDMI, RSR/WSR/XSR plus the confirmed special registers (SAR/LITBASE/PS/EPC1/EXCSAVE1/
// INTERRUPT/INTSET/INTCLEAR/INTENABLE/CCOUNT/CCOMPARE0/VECBASE/EXCCAUSE/EXCVADDR/PRID), the
// sync/system group (ISYNC/RSYNC/ESYNC/DSYNC/EXCW/MEMW/EXTW/NOP/BREAK/SYSCALL/SIMCALL/RFE/RFDE/
// RFI/RSIL/WAITI/ILL), and the rest of the 16-bit density set (ADD.N/ADDI.N/MOV.N/MOVI.N/BEQZ.N/
// BNEZ.N/RET.N/BREAK.N/NOP.N/ILL.N). The Loop option (LOOP*), Boolean option (BF/BT) and
// windowed-register instructions are absent from this core's own config and so aren't
// implemented; see docs/platforms.md for the full confirmation table and sourcing.
//
// This dialect narrows RISC-style operand *shapes* the same way Riscv32Assembler.h/MipsAssembler.h
// do (rcc's own convention across every load/store RISC backend here, not a real Xtensa
// assembler restriction): a load/store's base register and displacement are two plain, comma-
// separated operands, never `offset(reg)` syntax, and no bracketed memory operand exists at all.
//
// Throws std::runtime_error ("Esp8266Assembler: ...") on any assembly error.
std::string assembleEsp8266(const std::string &asmText);

// Separate-compilation entry point: like assembleEsp8266(), but an undefined symbol becomes a
// relocation, and every local address reference is relocated against ".." (IRAM, this object's
// own flash base) or "..d" (DRAM, this object's own RAM base) per GenericLinker.h's reserved-
// pseudo-symbol convention - matching whether the referenced label was last defined in `org`
// (IRAM) or `ramorg` (DRAM) space.
ObjectFile assembleEsp8266Object(const std::string &asmText);

// Like assembleEsp8266(), but returns a plain-text FILE/SYM/LINE debug map instead of the IRAM
// image bytes - see docs/debug-map.md. `symbols` is the exact (label, isFunc) list
// Esp8266Codegen's own debugSymbols_ collects.
std::string assembleEsp8266DebugMap(const std::string &asmText, const std::string &sourcePath,
                                     const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
