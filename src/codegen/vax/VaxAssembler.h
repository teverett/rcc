#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Ad-hoc COFF machine ID for this dialect, ASCII "VA" (no real VAX COFF ID exists).
constexpr uint16_t kVaxCoffMachine = 0x5641;

// Load/entry address for a linked whole program; must match VaxCodegen.cpp's kBaseAddress.
constexpr uint32_t kVaxBaseAddress = 0x00004000u;

// A 32-bit little-endian address field (absolute mode, a symbolic immediate, a symbolic
// displacement, or a `dw`/`.long` data word). The field holds the constant addend; the linker
// adds the symbol's final address.
constexpr uint16_t kVaxRelocAbs32 = 1;
// A longword PC-relative displacement (relative or relative-deferred mode naming a symbol). The
// field holds the constant addend; the linker stores symbol + addend minus the address just past
// the field.
constexpr uint16_t kVaxRelocRel32 = 2;

// In-process two-pass assembler for the full VAX instruction set of the VAX Architecture
// Reference Manual (the 304 native-mode instructions: integer, F/D/G/H floating point, octaword,
// bit field, branch, procedure call, queue, character string, decimal string, EDITPC, CRC and
// privileged instructions), in VAX MACRO operand syntax:
//
//   Rn  r0-r11, ap, fp, sp, pc        (Rn)  -(Rn)  (Rn)+  @(Rn)+
//   D(Rn)  @D(Rn)  @(Rn)              displacement, displacement deferred
//   #n  S^#n  I^#n                    literal or immediate (#1.5 for a floating operand)
//   @#addr                            absolute
//   addr  @addr                       PC relative, PC relative deferred
//   B^ W^ L^                          force a displacement's size (B^4(r1), L^label)
//   base[Rx]                          index mode on any indexable base
//
// `#n` becomes a short literal when its value is known on the first pass and fits (0-63, or
// one of the 64 floating literal values), else an immediate of the operand's size. A
// displacement picks the shortest size for a value known on the first pass, else a longword;
// a relative address picks the shortest size for a label already defined, else a longword, and
// in an object file every symbolic relative address is a longword relocated against its symbol.
//
// Branch operands are labels. `jbr` is `brw`, and `jeql`/`jneq`/`jgtr`/`jleq`/`jgeq`/`jlss`/
// `jgtru`/`jlequ`/`jgequ`/`jlssu` are the inverse byte branch over a `brw`, reaching the whole
// word range. `caseb`/`casew`/`casel` take their three operands; the displacement table follows
// as `.word target-base` lines. `bugw n`/`bugl n` emit their message identifier inline.
//
// Directives: `org`, `name = expr`, `db`/`.byte`, `dh`/`.word` (16 bits), `dw`/`.long` (32 bits).
// Numbers are decimal, octal with a leading 0 or hex with 0x; expressions use C operators.
// `__line N` records a debug-map line; `__asmline N` maps the following lines to C source lines
// N, N+1, ... for error messages (`__asmline 0` ends it). Throws std::runtime_error on any
// assembly error.
std::string assembleVax(const std::string &asmText);

// The separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`): assembles
// `asmText` (generated at `org 0`) like assembleVax(), except an undefined symbol defers as
// a relocation instead of erroring, and every absolute address of a label in this file
// relocates against the reserved pseudo-symbol ".." (the object's base).
ObjectFile assembleVaxObject(const std::string &asmText);


std::string assembleVaxDebugMap(const std::string &asmText, const std::string &sourcePath,
                                const std::vector<std::pair<std::string, bool>> &symbols,
                                bool allowExternal = false);

}  // namespace rcc
