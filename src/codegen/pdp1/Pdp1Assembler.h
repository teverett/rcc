#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace rcc {

// In-process two-pass assembler for the PDP-1 instruction set of the DEC PDP-1 Handbook (F-15D),
// used for both Pdp1Codegen.cpp's output and `asm { }` blocks; tests/isa/pdp1.txt lists every
// accepted form. This target has no separate compilation, so there is no object/relocation output.
//
// Throws std::runtime_error on any assembly error; an error inside an `asm { }` block names its C
// source line.
enum class Pdp1OutputFormat { List, Rim };

// The relocation base (word address) a pdp1 whole-program compile starts
// from. Kept at 0 (unlike pdp7's reserved low region): this target's
// 4096-word address space is a quarter of pdp7's 8192, and nothing about
// this backend's own runtime or calling convention needs a reserved low
// region of its own.
constexpr uint32_t kPdp1BaseAddress = 0;

// PDP-1 instruction words place a 12-bit address field in the low 12 bits
// (mask 07777) - an address at or above 4096 collides with the opcode/
// indirect-bit fields above it instead of erroring.
constexpr uint32_t kPdp1AddressFieldLimit = 4096;  // 010000 octal

// The runtime call stack (`__sp`) starts at 4095, the top of the 12-bit
// address field, and grows downward with no bounds check - same shape as
// pdp7's, scaled to this target's quarter-size address space.
constexpr uint32_t kPdp1StackReserve = 256;
constexpr uint32_t kPdp1StackSafeLimit = kPdp1AddressFieldLimit - kPdp1StackReserve;

std::string assemblePdp1(const std::string &asmText, Pdp1OutputFormat format);

// Assembles `asmText` and returns a plain-text FILE/SYM/LINE debug map -
// see Pdp7Assembler.h's own comment on assemblePdp7DebugMap() for the
// shared format and the exact-symbol-list `symbols` parameter (this
// target has no object/relocatable format at all - see this header's own
// class comment - so unlike pdp7's there's no format to exclude here).
std::string assemblePdp1DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols);

}  // namespace rcc
