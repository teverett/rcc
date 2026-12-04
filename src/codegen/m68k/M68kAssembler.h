#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Selects which mnemonics assembleM68k()/assembleM68kObject()/assembleM68kDebugMap() accept.
// M68010 additionally accepts MOVE from CCR, RTD, MOVEC (with SFC/DFC/USP/VBR) and BKPT; every
// other instruction is identical between the two and encodes the same way on both.
enum class M68kCpu { M68000, M68010 };

// Custom, non-registered COFF machine ID. Distinct from mc68328's despite sharing
// the 68000 instruction set and the same reset-vector-table entry shape, since the
// two backends are otherwise independent object producers and must not be linked
// together.
constexpr uint16_t kM68kCoffMachine = 0x6800;

// Load address for linked programs; matches the raw-format entry address (address 0,
// where the reset vector table lives) so linked and single-file output behave
// identically.
constexpr uint32_t kM68kBaseAddress = 0;

// The only relocation kind needed: a big-endian 32-bit absolute patch (68000 is
// big-endian). A branch or pc-relative reference must stay within one object file.
constexpr uint16_t kM68kRelocAbs32 = 1;

// Load address for a `68010-sun2` program, entered via the PROM monitor's `g` command
// (a JSR, not a hardware reset - see M68kCodegen.cpp's own comment on its Sun2 entry
// sequence). Address 0 upward is the monitor's own `sunromvec` jump table and workspace
// (src/rt/sun2/sun2.h), not available to a loaded program. Chosen to leave generous
// headroom below for that workspace; not verified against real Sun-2 hardware or a
// working emulator (see docs/known-bugs.md's Sun-2 emulator entry) - revisit once one
// exists.
constexpr uint32_t kSun2BaseAddress = 0x2000;
// Stack top for a `68010-sun2` program; matches kInitialSP's address but is a unitless
// pick for this target, not derived from a documented hardware limit - the Sun-2
// Architecture Manual states only that main memory is "1..4 MBytes" for the Multibus
// implementation. Same unverified-until-a-real-machine-or-emulator caveat as
// kSun2BaseAddress above.
constexpr uint32_t kSun2StackTop = 0x100000;

// Two-pass assembler for the full MC68000 instruction set in Motorola syntax: `move.l #5,d0`,
// `(a0)`, `(a0)+`, `-(sp)`, `8(a6)`, `4(a0,d1.w)`, `label(pc)`, `label.w`, `#imm`, register
// lists such as `d0-d3/a2`. A bare expression operand is an absolute long address. A Bcc/BRA/BSR
// without a size suffix is the 16-bit-displacement form; `.s` selects the 8-bit one. An immediate
// source to ADD/SUB/AND/OR/EOR/CMP becomes the matching ADDI/SUBI/... form (ADDA/SUBA/CMPA for an
// address-register destination). Directives: `org`, `dc.b/.w/.l` (also `db`/`dw`/`dl`), `ds.b/.w/.l`,
// `even`, `name = expr`/`name equ expr`. Every instruction must start at an even address.
// Instructions of later 680x0 parts and coprocessors are rejected. Throws std::runtime_error on
// any assembly error; an error inside an `asm { }` block names its C source line.
std::string assembleM68k(const std::string &asmText, M68kCpu cpu = M68kCpu::M68000);

// Separate-compilation entry point: assembles `asmText` (emitted with org 0) like
// assembleM68k(), but defers undefined symbols as relocations instead of erroring,
// and additionally relocates every absolute reference, even to a same-file label,
// against the reserved pseudo-symbol ".." since labels resolve to an offset from
// org 0 until the link-time base is added.
ObjectFile assembleM68kObject(const std::string &asmText, M68kCpu cpu = M68kCpu::M68000);


std::string assembleM68kDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false, M68kCpu cpu = M68kCpu::M68000);

}  // namespace rcc
