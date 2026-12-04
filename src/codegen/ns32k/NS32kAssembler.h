#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Ad-hoc COFF machine ID for this dialect (0x3200, for "32000"); no documented NS32000 COFF
// machine ID is available to use instead.
constexpr uint16_t kNs32kCoffMachine = 0x3200;

// Load/entry address for a linked whole program: the NS32000 starts executing at address 0
// after reset. Must match NS32kCodegen.cpp's kBaseAddress.
constexpr uint32_t kNs32kBaseAddress = 0x00000000u;

// A 32-bit little-endian data longword (`dw`/`.long`). The field holds the addend.
constexpr uint16_t kNs32kRelocAbs32 = 0;
// A 32-bit big-endian immediate (`$label` in a double-word immediate). The field holds the addend.
constexpr uint16_t kNs32kRelocImm32 = 1;
// A 4-byte displacement field (11xxxxxx encoding, 30-bit signed value) holding an absolute address:
// absolute mode, or a symbolic displacement in any other mode. The field holds the addend.
constexpr uint16_t kNs32kRelocDisp32 = 2;
// A 4-byte displacement field holding a PC-relative distance, measured from the first byte of the
// instruction. The field holds the addend plus the field's offset from the instruction's first
// byte, so the linker stores symbol + addend minus the field's own final address.
constexpr uint16_t kNs32kRelocPcDisp32 = 3;

// Encodes `v` as an NS32000 displacement of `n` bytes (1, 2 or 4), most significant byte first.
// Throws std::runtime_error if it doesn't fit.
std::vector<uint8_t> encodeNs32kDisplacement(int64_t v, int n);
// Decodes the displacement at `bytes[at]`, returning its value and setting `*length`.
int32_t decodeNs32kDisplacement(const std::vector<uint8_t> &bytes, size_t at, int *length);

// In-process assembler for the full Series 32000 instruction set (NS32016, NS32032, NS32332 and
// NS32532 CPUs, the NS32081/NS32381 floating-point units, the NS32082/NS32532 memory management
// instructions and the custom-slave instructions), from National Semiconductor's Series 32000
// databook instruction formats (Appendix A) in this operand syntax:
//
//   r0-r7  f0-f7                  register (f for a floating operand)
//   disp(rN)                      register relative
//   disp2(disp1(fp|sp|sb))        memory relative
//   disp(fp)  disp(sp)  disp(sb)  memory space
//   $expr  $1.5                   immediate (a bare constant with no symbol in it is one too)
//   @expr                         absolute
//   ext(disp1)+disp2              external
//   tos                           top of stack
//   label  *+disp  disp(pc)       program memory (PC relative)
//   base[rN:b|w|d|q]              scaled index on any non-immediate base
//
// The names r0-r7, f0-f7, fp, sp, sb, pc, tos and ext are reserved and can't be symbols.
//
// Displacements, branch targets included, are relative to the instruction's first byte and are
// sized to the shortest of the 1-, 2- and 4-byte encodings that holds them; forward references are
// resolved by repeating the layout pass until every size settles. Register lists are written
// `[r0,r3]`, string options as `b`, `w`, `u` operands, SETCFG options `[i,f,m,c]` and CINV options
// `[a,i,d]`. MOVM/CMPM take their length in bytes, INSS/EXTS an offset 0-7 and a length 1-32.
//
// Directives: `org`, `name = expr`, `db`/`.byte`, `dh`/`.word` (16 bits), `dw`/`.long` (32 bits),
// all little-endian. Numbers are decimal, octal with a leading 0 or hex with 0x; expressions use
// C operators. `__line N` records a debug-map line; `__asmline N` maps the following lines to C
// source lines N, N+1, ... for error messages (`__asmline 0` ends it). Throws std::runtime_error
// on any assembly error.
std::string assembleNs32k(const std::string &asmText);

// Separate compilation (`--format=coff`/`elf`/`macho`/`aout`): like assembleNs32k() on text
// generated at `org 0`, except an undefined symbol becomes a relocation and every absolute
// address of a label in this file relocates against the reserved pseudo-symbol "..".
ObjectFile assembleNs32kObject(const std::string &asmText);

std::string assembleNs32kDebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

}  // namespace rcc
