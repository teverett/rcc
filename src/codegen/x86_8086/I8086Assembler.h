#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// The in-process two-pass assembler for 16-bit real-mode x86, NASM syntax: the full Intel
// 8086/8088 instruction set (every addressing mode, byte and word registers, segment
// overrides, string instructions with repeat prefixes, near and far control transfers), plus
// the 80286 additions when assembling for --target=i286. tests/isa/x86_8086.txt lists every
// form with its encoding.
//
// An instruction's size depends only on its text: a literal number picks the shortest
// displacement or immediate form, a symbol always gets the 16-bit one. `jmp label` is always
// near (rel16) and `jmp short label` short (rel8); a conditional jump starts short and becomes
// a reversed short jump around a near `jmp` when its target is out of range.
//
// Throws std::runtime_error on any assembly error.
enum class I8086OutputFormat { Bin, Coff, Elf };

// Custom, non-registered COFF machine ID (real 8086/DOS tooling used OMF, not COFF).
constexpr uint16_t kI8086CoffMachine = 0x0086;

// `--target=8086-dos`'s own machine ID: same instruction encoding as plain `8086`, but
// a genuinely different entry/exit convention (see I8086LinkerFactory.cpp's
// `makeI8086DosLinker()`), so it gets its own reserved ID rather than sharing
// `kI8086CoffMachine` - the two conventions are link-incompatible, and GenericLinker's
// own machine-type check (GenericLinker.cpp) is what catches an attempt to mix them.
constexpr uint16_t kI8086DosCoffMachine = 0x0D86;

// `allowExternal` is separate compilation's switch (--format=coff): when true, a
// label this text doesn't define becomes a COFF relocation instead of a hard error,
// and ORG is whatever the text says (an object's `ORG 0`, not the whole-program
// `kI8086BaseAddress`/`kI8086DosBaseAddress` - placement is the linker's job).
// `machineType` is stamped into the resulting object/ELF unchanged (see
// `ObjectFile::machineType`); it only matters for `Coff`/`Elf`, never `Bin`.
std::string assembleI8086(const std::string &asmText, I8086OutputFormat format, bool allowExternal = false,
                           uint16_t machineType = kI8086CoffMachine);

// The fixed load address every whole-program 8086 compile starts from - a bare flat
// binary with no boot-sector/BIOS convention of any kind (that's out of scope for this
// project; see I8086LinkerFactory.cpp's own entry-stub comment).
constexpr uint32_t kI8086BaseAddress = 0x1000;

// `--target=8086-dos`'s own load address: DOS loads a `.com` program at offset `0x100`
// within the one segment it hands the process (CS=DS=ES=SS, all already set up by DOS
// itself) - see `makeI8086DosLinker()`'s own entry-stub comment.
constexpr uint32_t kI8086DosBaseAddress = 0x100;

// Relocation `type` values an 8086 object's ObjRelocation entries use: both are plain
// additive/relative 16-bit patches (GenericLinker's patchAbs16/patchRel16).
constexpr uint16_t kI8086RelocAbs16 = 1;
constexpr uint16_t kI8086RelocRel16 = 2;

// Like assembleI8086(asmText, Coff, true, machineType), but returns the format-neutral
// ObjectFile directly instead of serialized COFF bytes - avoids a serialize-then-
// deserialize round trip when the linker assembles its own synthesized entry object.
ObjectFile assembleI8086Object(const std::string &asmText, uint16_t machineType = kI8086CoffMachine);

// Assembles like assembleI8086(asmText, Bin), then formats a plain-text FILE/SYM/LINE
// debug map against the result (see Backend::debugMap()'s own comment in
// src/codegen/Codegen.h) - `symbols` is the exact (label, isFunc) list I8086Codegen's own
// debugSymbols_ collects.
std::string assembleI8086DebugMap(const std::string &asmText, const std::string &sourcePath,
                                   const std::vector<std::pair<std::string, bool>> &symbols,
                                     bool allowExternal = false);

// The same assembler with the 80286's additions enabled: `push` of an immediate, `pusha`/
// `popa`, `imul` by an immediate, a shift/rotate by an immediate count other than 1, `bound`,
// `enter`/`leave`, `insb`/`insw`/`outsb`/`outsw`, and the protected-mode group (`lgdt`/`sgdt`/
// `lidt`/`sidt`/`lldt`/`sldt`/`ltr`/`str`/`lmsw`/`smsw`/`clts`/`arpl`/`lar`/`lsl`/`verr`/`verw`).
// assembleI8086() rejects every one of those with a "needs --target=i286" error.
std::string assembleI286(const std::string &asmText, I8086OutputFormat format = I8086OutputFormat::Bin,
                          bool allowExternal = false, uint16_t machineType = kI8086CoffMachine);
ObjectFile assembleI286Object(const std::string &asmText, uint16_t machineType = kI8086CoffMachine);
std::string assembleI286DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

}  // namespace rcc
