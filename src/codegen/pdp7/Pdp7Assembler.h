#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// In-process two-pass assembler for the PDP-7 instruction set of the DEC PDP-7 User Handbook
// (F-75) and the PDP-7 Symbolic Assembler's permanent symbols, plus PDP-7 Unix's `sys`; used for
// both Pdp7Codegen.cpp's output and `asm { }` blocks. tests/isa/pdp7.txt lists every accepted
// form and every rejected one.
//
// Throws std::runtime_error on any assembly error; an error inside an `asm { }` block names its C
// source line.
enum class Pdp7OutputFormat { A7Out, List, Ptr, Rim, Coff };

// This target's own custom, non-registered COFF machine ID (PDP-7
// predates COFF) - exported so Pdp7LinkerFactory.cpp can check an
// input object's embedded machine type against `--target`.
constexpr uint16_t kPdp7CoffMachine = 0x1987;

// The relocation base (word address) every whole-program pdp7 compile
// starts from; Pdp7LinkerFactory.cpp's sequential object layout starts
// from the same place.
constexpr uint32_t kPdp7BaseAddress = 4096;

// PDP-7 instruction words OR a resolved address into the low 13 bits
// of the opcode word; an address at or above 8192 (bit 13) silently
// collides with the opcode bits instead of erroring. Exported because
// both this file's `Assembler::storeWord()` (whole-program path) and
// Pdp7LinkerFactory.cpp's relocation patch functions (separate-
// compilation/`--link` path) must enforce it independently.
constexpr uint32_t kAddressFieldLimit = 010000 << 1;  // 020000 octal = 8192 decimal

// The runtime call stack (`__sp`, declared 8191 in both
// Pdp7Codegen.cpp::generate() and Pdp7LinkerFactory.cpp's entry
// object) starts at the top of the address space and grows downward
// per call, with no reserved region or bounds check - a symbol too
// close to that top gets silently overwritten by ordinary stack
// usage. `kStackReserve` is a safety margin well beyond any real call
// depth this project's test programs need.
constexpr uint32_t kStackReserve = 512;
constexpr uint32_t kStackSafeLimit = kAddressFieldLimit - kStackReserve;

// Relocation `type` values a pdp7 object's `ObjRelocation` entries
// use, exported so Pdp7LinkerFactory.cpp patches words the same way.
// The assembler emits Add for a `+` or unsigned (OR) reference, since
// OR and add agree on a still-zero address field and add keeps a
// following `+N`, and Sub for a `-` one; Or is still accepted from
// objects that carry it.
constexpr uint16_t kPdp7RelocOr = 1;
constexpr uint16_t kPdp7RelocAdd = 2;
constexpr uint16_t kPdp7RelocSub = 3;

// `allowExternal` is real separate compilation's switch
// (`--format=coff`): when true, an undefined symbol is deferred as a
// relocation in the COFF output instead of erroring, and the
// relocation base (`..`) starts at 0 instead of `kPdp7BaseAddress`,
// since the linker places the object's text wherever it lays out the
// program. Only meaningful for `Coff`; every other format is a
// complete, final, single-file program.
std::string assemblePdp7(const std::string &asmText, Pdp7OutputFormat format, bool allowExternal = false);

// Assembles `asmText` (generated with relocation base `..` at 0, not
// `kPdp7BaseAddress`) like `assemblePdp7(asmText, Coff, true)`, but
// returns the format-neutral ObjectFile directly instead of
// serialized COFF bytes. Used by Pdp7LinkerFactory.cpp's
// `makePdp7Linker()` for both real user objects and its synthesized
// entry object, avoiding a serialize/deserialize round trip.
ObjectFile assemblePdp7Object(const std::string &asmText);

// Assembles `asmText` (a whole-program compile, not `--format=coff` - see
// Backend::debugMap()'s own comment on why a relocatable object isn't
// supported here) and returns a plain-text FILE/SYM/LINE debug map:
// `sourcePath` becomes the one FILE record; every `__line N` pseudo-op
// Pdp7Codegen.cpp emits (see its own emitSourceLine()) becomes a LINE
// record at the address it was assembled at. `symbols` is the exact set of
// (label name, isFunc) pairs to resolve into SYM records (FUNC/DATA) -
// Pdp7Codegen.cpp's own `debugSymbols_` (populated as it emits each real
// Function/Global's label), not a prefix guess over every label this
// assembler ever sees: Pdp7Codegen.h's label() helpers prefix plenty of
// purely internal per-function cells (`_P0`, `_LF2`, `_fast`, ...) with
// that same function's own "FN_<name>" label, so filtering on the prefix
// alone would wrongly surface those as if they were real symbols too.
std::string assemblePdp7DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

}  // namespace rcc
