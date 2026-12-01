#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This target's own custom COFF/object-format machine ID (no real one exists for this dialect).
constexpr uint16_t kPdp10CoffMachine = 0x1010;

// Load/entry address for a linked whole program; matches Pdp10Codegen.cpp's raw-format
// kBaseAddress.
constexpr uint32_t kPdp10BaseAddress = 0010000;

// The only relocation kind: an 18-bit address in a word's low 18 bits (an instruction's Y
// field, a `dw` word or the right half of an `xwd`). The patch clears the field first, so a
// base shift followed by an external symbol composes.
constexpr uint16_t kPdp10RelocAbs18 = 1;

// In-process two-pass assembler for the KL10 instruction set (DECsystem-10/DECSYSTEM-20
// Processor Reference Manual, AD-H391A-T1, Appendix A), parsed with the shared
// grammar/rccasm/RccAsm.g4 grammar. tests/isa/pdp10.txt lists every accepted mnemonic with its
// encoding.
//
// Instruction word: opcode(9) | ac(4) | i(1) | x(4) | y(18).
//
//   mnemonic ac,E     mnemonic E     (ac 0)
//
// `ac` is an expression evaluating to 0-15. `E` is an address expression with optional
// indirection and indexing:
//
//   y          y(x)       (x)        i y        i y(x)      [x+y]      i[x+y]
//
// `i` as a leading word sets the indirect bit (MACRO-10's `@`); a trailing unsigned `(x)`
// names index register x; `[x+y]`/`[x-y]` is the same indexing written as a bracket, x first.
// `y` must fit 18 bits, either 0..0777777 or a negative value down to -0400000 (stored as its
// 18-bit two's complement).
//
// In-out instructions (BLKI, DATAI, BLKO, DATAO, CONO, CONI, CONSZ, CONSO) take a device code in
// place of `ac`: a multiple of 4 from 0 to 0774, or one of the KL10 internal devices APR, PI,
// PAG, CCA, TIM, MTR. Mnemonics that fix the AC or device field (HALT, JFOV, APRID, ...) take
// only `E`, which may be omitted. EXTEND's extended-instruction mnemonics (CMPSL ... GFSC)
// assemble the word EXTEND points at.
//
// Mnemonics that belong only to the KS10 (UMOVE, RDIO, WRAPR, ...) or only to the KA10/KI10
// (RSW) are rejected, as are JRST functions the KL10 executes as MUUOs.
//
// Numbers are decimal, octal with a leading 0, or hex with 0x.
//
// Directives: `org n` sets the location counter; `dw v, ...` emits one 36-bit word per
// operand; `xwd l,r` emits one word from two 18-bit halves; `name = expr` defines a symbol.
// `__line N` records a debug-map line; `__asmline N` maps the following lines to C source
// line N, N+1, ... for error messages (`__asmline 0` ends the mapping).
//
// Throws std::runtime_error on any assembly error; an error inside an `asm { }` block names
// its C source line and the offending text.
std::string assemblePdp10(const std::string &asmText);

// Separate-compilation entry point: like assemblePdp10(), except an undefined symbol becomes
// a relocation instead of an error.
ObjectFile assemblePdp10Object(const std::string &asmText);

std::string assemblePdp10DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

}  // namespace rcc
