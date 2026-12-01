#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom machine ID; no standard COFF/ELF machine type exists for MCS-51.
constexpr uint16_t kMCS51CoffMachine = 0x8051;

// Real 8051 reset vector (CODE address 0); used as the org for both
// --format=raw and object-mode output.
constexpr uint32_t kMCS51BaseAddress = 0;

// Runtime layout shared by MCS51Codegen and MCS51LinkerFactory. The fixed two-byte
// pseudo-registers live in internal RAM 0x30-0x3F, above the four register banks (0x00-0x1F) and
// the bit-addressable area (0x20-0x2F); the hardware stack starts right after them.
constexpr const char *kMCS51PseudoRegisterEquates =
    "_ac = 0x30\n_bc = 0x32\n_cx = 0x34\n_dx = 0x36\n_ptr = 0x38\n_fp = 0x3A\n_ssp = 0x3C\n_sg = 0x3E\n_lc = 0x3F\n";
constexpr int kMCS51StackPointerInit = 0x3F;
// The software call-frame stack every activation's locals/params are carved out of: one XDATA
// buffer, overflow past it unchecked.
constexpr const char *kMCS51FrameStackLabel = "__frame_stack";
constexpr int kMCS51FrameStackBytes = 2048;
// Each separately compiled object's global-initializer routine; the linker renames it per object
// and calls every one before `main`.
constexpr const char *kMCS51InitLabel = "__init";

// Big-endian 16-bit additive relocation (RelocKinds::patchAbs16BE), for LJMP/LCALL targets,
// `mov dptr,#imm16` and `dw`: against a symbol, or against the pseudo-symbol ".." (this object's
// CODE base) or "..d" (its XDATA base) for a label defined in the same object.
constexpr uint16_t kMCS51RelocAbs16 = 1;

// AJMP/ACALL's 11-bit page address (patchMCS51Addr11()), against the target label's own name.
// The opcode byte's top three bits and the following byte hold an addend.
constexpr uint16_t kMCS51RelocAddr11 = 2;

// Two-pass in-process assembler for the full Intel MCS-51 instruction set in Intel syntax:
// `mov a,#5`, `mov @r0,a`, `movx a,@dptr`, `movc a,@a+dptr`, `jb acc.7,L`, `anl c,/0x20`, ...
// Mnemonics, registers and predefined SFR/bit names (acc, b, psw, sp, dpl, dph, p0-p3, ie, ip,
// tcon, tmod, th0/tl0, scon, sbuf, pcon, the 8052's timer 2, ar0-ar7, cy, ov, ea, ...) are
// case-insensitive; labels are case-sensitive. Numbers are decimal, 0x/0b-prefixed or
// h-suffixed. `jmp`/`call` with an address always mean LJMP/LCALL.
//
// Directives: `org` (before any code), `name = expr` / `name equ expr`, `db`, `dw` (high byte
// first), `ds`, `label: xdata <count>` (reserves XDATA bytes, resolved only by `mov dptr,#label`),
// `__line N` (debug map) and `__asmline N` (maps the following lines to C source line N, N+1, ...
// for error messages; `__asmline 0` ends it).
//
// --format=raw requires every symbol to resolve within this one file and produces a fully
// resolved image. Throws std::runtime_error on any assembly error.
std::string assembleMCS51(const std::string &asmText);

// Separate-compilation entry point (--format=coff/elf/macho/aout/objraw). A 16-bit CODE or XDATA
// address of a same-file label is relocated against ".."/"..d", an undefined symbol against its
// name. 8-bit fields and short branches can't hold a relocatable address.
ObjectFile assembleMCS51Object(const std::string &asmText);

std::string assembleMCS51DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

// Link-time patcher for kMCS51RelocAddr11; throws if the target leaves the instruction's 2K page.
void patchMCS51Addr11(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr);

}  // namespace rcc
