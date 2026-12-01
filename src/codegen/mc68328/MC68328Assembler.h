#pragma once

#include <cstdint>
#include <utility>
#include <string>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom machine ID for this target (no registered COFF/object-format ID exists for the MC68328),
// distinct from m68k's kM68kCoffMachine since objects for the two are never link-compatible: only
// this backend expects the linker to synthesize a reset vector table.
constexpr uint16_t kMC68328CoffMachine = 0x6328;

// The only relocation kind: a big-endian 32-bit absolute patch. A branch or pc-relative reference
// must stay within one object file.
constexpr uint16_t kMC68328RelocAbs32 = 1;

// Two-pass assembler for the MC68328's CPU core, an MC68EC000 whose instruction set is exactly the
// MC68000's, in Motorola syntax. The instruction encoder, syntax, directives and rejection rules
// are those of ../m68k/M68kAssembler.h (assembleM68k()); this target adds its own object machine
// ID and error prefix. Throws std::runtime_error on any assembly error; an error inside an
// `asm { }` block names its C source line.
std::string assembleMC68328(const std::string &asmText);

// Separate-compilation entry point (`--format=coff`/`elf`/`macho`/`aout`/`objraw`): like
// assembleMC68328(), but an undefined symbol is deferred as a relocation instead of a hard error,
// and every absolute-address reference also gets a relocation against the pseudo-symbol ".."
// (the object's eventual linked base), since labels resolve relative to `org 0` until that base
// is added.
ObjectFile assembleMC68328Object(const std::string &asmText);

std::string assembleMC68328DebugMap(const std::string &asmText, const std::string &sourcePath,
                                    const std::vector<std::pair<std::string, bool>> &symbols,
                                    bool allowExternal = false);

}  // namespace rcc
