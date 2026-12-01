#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom machine ID for this target (no real one is registered); checked by
// PIC18LinkerFactory.cpp against an input object's embedded machine type. Distinct from PIC16's.
constexpr uint16_t kPIC18CoffMachine = 0xFC18;

// Code-space load/start address: the hardware reset vector (0x000000).
constexpr uint32_t kPIC18BaseAddress = 0;

// Program memory of the modeled PIC18F2420: 16 KB, 8192 16-bit words (word addresses
// 0x0000-0x1FFF).
constexpr uint32_t kPIC18ProgramWords = 0x2000;

// One past the last byte of the PIC18F2420's Access RAM (0x00-0x7F), the only data memory this
// target allocates.
constexpr uint32_t kPIC18RamEnd = 0x80;

// Start of the linked Harvard data space. The first 84 bytes of Access RAM (0x00-0x53) hold the
// fixed pseudo-registers (ac/bc/cx/dx 2 bytes each, ptr 1, SP 1, SSTACK 24, FP 1, NFP 1,
// FSTACK 48), declared as the same compile-time equates in every object.
constexpr uint32_t kPIC18DataBaseAddress = 0x54;

// GOTO/CALL's 20-bit absolute word address needs three relocation kinds: GenericLinker resolves
// to a byte address, which is halved before adding to `k`, and the 20-bit sum spans two
// instruction words (low 8 bits in the first word's low byte, next 8 in the second word's low
// byte, top 4 in the low nibble of the second word's high byte).
constexpr uint16_t kPIC18RelocGotoCallLo = 1;
constexpr uint16_t kPIC18RelocGotoCallMid = 2;
constexpr uint16_t kPIC18RelocGotoCallHiNibble = 3;

// A data-space reference (an 8-bit Access Bank `f` or literal field, or the low byte of MOVFF's
// or LFSR's 12-bit address) gets one single-byte additive patch: linked data never leaves Access
// RAM, so the high bits never change. PIC18LinkerFactory.cpp's `patchDataAbs8` bound-checks it.
constexpr uint16_t kPIC18RelocDataAbs8 = 4;

// MOVLW's 8-bit literal field set to the low/next-8-bits byte of a code label's linked byte
// address (the codegen's MOVLWCL/MOVLWCH pair). The field is 0 before linking.
constexpr uint16_t kPIC18RelocCodeLo = 5;
constexpr uint16_t kPIC18RelocCodeHi = 6;

// Prefix of an object's global-initialization routine under separate compilation (see
// PIC18Codegen.cpp's generate()); the linker's entry sequence calls every code symbol with this
// prefix before `main`.
inline const std::string kPIC18InitPrefix = "fn___rcc_init_";

// In-process two-pass assembler for the PIC18 standard instruction set (all 75 instructions of
// DS39500A Table 31-1), plus the codegen's MOVLWCL/MOVLWCH pseudo-ops. Produces PIC18 machine
// code (16-bit words, little-endian) wrapped in Intel HEX. Code addresses (labels, `org`,
// GOTO/CALL targets) are word addresses; data addresses are bytes, reserved by `orgram`/`res`.
// The extended instruction set (XINST) is rejected.
//
// Throws std::runtime_error on any assembly error.
std::string assemblePIC18(const std::string &asmText);

// Throws when a program of `words` instruction words doesn't fit in `kPIC18ProgramWords`.
void checkPIC18ProgramSize(size_t words);

// Separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`/`objraw`): assembles
// `asmText` like assemblePIC18() does, except an undefined symbol becomes a relocation instead of
// an error, and every reference to one of this object's own labels also gets a relocation
// (against ".." for code, "..d" for data, or the code label itself for MOVLWCL/MOVLWCH). Every
// code label's value is a byte offset into `.textBytes` (word offset times two) and every data
// label's a byte offset into this object's `dataSize` reservation.
ObjectFile assemblePIC18Object(const std::string &asmText);

// Like assemblePIC18(), but returns a plain-text FILE/SYM/LINE debug map instead of the Intel HEX
// bytes - see docs/debug-map.md. `symbols` is the exact (label, isFunc) list PIC18Codegen's own
// debugSymbols_ collects.
std::string assemblePIC18DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols,
                                   bool allowExternal = false);

}  // namespace rcc
