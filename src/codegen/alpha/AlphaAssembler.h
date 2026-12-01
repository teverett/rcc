#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Non-registered COFF machine ID this project uses for the Alpha dialect
// below; matches the real historical Windows NT/Alpha value (IMAGE_FILE_MACHINE_ALPHA).
constexpr uint16_t kAlphaCoffMachine = 0x0184;

// Load/entry address for a linked whole program; must match AlphaCodegen.cpp's own
// kBaseAddress so a linked program behaves like a single-file one.
constexpr uint32_t kAlphaBaseAddress = 0x00120000u;

// Local relocation kinds, not GenericLinker::RelocKinds: an `ldah`/`lda` split address load
// and a plain `dw` data word don't share one additive-patch shape.
//
// A symbolic displacement on `ldah` takes the high half of a 32-bit address and on any other
// memory-format instruction the low half, the %hi/%lo convention: the low half's 16-bit
// displacement sign-extends, so the high half absorbs a +1 whenever the low half's bit 15 is
// set. kAlphaRelocHigh carries that adjustment; kAlphaRelocLow is a plain additive 16-bit low
// half.
constexpr uint16_t kAlphaRelocHigh = 1;
constexpr uint16_t kAlphaRelocLow = 2;
// A plain 32-bit data word (`dw`); ordinary additive patch.
constexpr uint16_t kAlphaRelocAbs32 = 3;

// In-process two-pass assembler for the DEC Alpha AXP, parsing the shared
// grammar/rccasm/RccAsm.g4 with standard Alpha operand order and syntax. It encodes the whole
// architected instruction set of a 21264-class CPU (base ISA plus the BWX, FIX, CIX and MVI
// extensions); tests/isa/alpha.txt lists every accepted form with its instruction word.
//
//   Memory      ldq ra,disp(rb)  stt fa,disp(rb)  lda ra,sym(rb)  ldq ra,(rb)  ldq ra,disp
//   Misc        mb  rpcc ra  fetch 0(rb)  wh64 (rb)
//   Branch      beq ra,label  fbne fa,label  br [ra,]label  bsr [ra,]label
//   Jump        jsr [ra,](rb)[,hint]  ret [ra,(rb)[,hint]]  jmp  jsr_coroutine
//   Operate     addq ra,rb,rc  addq ra,lit,rc (lit 0..255)  sextb rb,rc  implver rc
//   FP operate  addt/sud fa,fb,fc  cvttq/svc fb,fc  itoft ra,fc  ftoit fa,rc  mt_fpcr fa
//   PALcode     call_pal func  halt  bpt  bugchk  imb  rduniq  wruniq  gentrap  draina
//   Pseudo      nop unop fnop mov clr not negl negq sextl fmov fneg fabs fclr, and the
//               aliases or/andnot/xornot
//
// Registers: v0 t0-t7 s0-s5 fp(s6) a0-a5 t8-t11 ra t12(pv) at gp sp zero or $0-$31; f0-f31
// or $f0-$f31. Qualifiers follow a '/' (`addt/sud`, `addq/v`). `db`/`dh`/`dw` emit 1/2/4-byte
// little-endian data. `__asmline N` maps the following lines to C source line N (0 clears
// it) so an error inside an `asm { }` block names its source line. Throws std::runtime_error
// on any assembly error.
std::string assembleAlpha(const std::string &asmText);

// The separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`): assembles
// `asmText` (generated at `org 0`) like assembleAlpha(), except an undefined symbol defers as
// a relocation instead of erroring, and every `ldah`/`lda`/`dw` address field - even to a label
// in this same file - also relocates against the reserved pseudo-symbol ".." (every label
// resolves only to "offset from org 0" until that base is added).
ObjectFile assembleAlphaObject(const std::string &asmText);


std::string assembleAlphaDebugMap(const std::string &asmText, const std::string &sourcePath,
                       const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
