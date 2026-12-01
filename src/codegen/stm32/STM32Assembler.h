#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// This target's custom COFF machine ID; no registered one exists for this STM32/Cortex-M3 dialect.
constexpr uint16_t kSTM32CoffMachine = 0x3332;

// Flash load address and reset-vector-table location once linked (matches STM32Codegen.cpp's kFlashBase).
constexpr uint32_t kSTM32BaseAddress = 0x08000000u;

// SRAM base: where the linker places every object's RAM reservation, one after another.
constexpr uint32_t kSTM32RamBaseAddress = 0x20000000u;

// SRAM size on the STM32F100RB (`stm32vldiscovery`): 8KB.
constexpr uint32_t kSTM32RamSize = 0x2000u;

// Relocation kinds patched by STM32LinkerFactory.cpp, numbered 0-3 so they fit a.out's 2-bit
// relocation type field:
//   Abs32     - a `dw` word holding an address (the vector table's reset-handler entry).
//   MovWLo    - low 16 bits of a movw/movt address pair.
//   MovTHi    - high 16 bits of the same pair.
//   Branch25  - bl/b.w's 25-bit PC-relative field (S/J1/J2/imm10/imm11 split).
constexpr uint16_t kSTM32RelocAbs32 = 0;
constexpr uint16_t kSTM32RelocMovWLo = 1;
constexpr uint16_t kSTM32RelocMovTHi = 2;
constexpr uint16_t kSTM32RelocBranch25 = 3;

// Prefix of the routine an object that defines initialized globals gets under separate
// compilation; the linker's entry sequence calls every one of them before `main`.
inline const std::string kSTM32InitPrefix = "fn___rcc_init_";

// The STM32 assembler is the ARMv7-M (Cortex-M3) assembler of src/codegen/armm (see
// ArmMAssembler.h for the instruction set and its UAL spelling) with flash and RAM as two
// separate address spaces: `org addr` places code and `dw`/`dh`/`db` data in the flash image,
// `ramorg addr` switches to RAM, where `label: ram n` reserves n bytes and nothing is stored in
// the image. Instructions inside an IT block, label-relative branch relaxation, `.w`/`.n` and
// the `__asmline` source-line mapping of `asm { }` errors all behave as on cortex-m3.
//
// Throws std::runtime_error ("STM32Assembler: ...") on any assembly error.
std::string assembleSTM32(const std::string &asmText);

// Separate-compilation entry point: like assembleSTM32(), but an undefined symbol becomes a
// relocation. A flash address is relocated against ".." (this object's flash base) and a RAM
// address against "..d" (its RAM base), so each object's flash code and RAM reservation are
// placed independently by the linker. RAM labels become data symbols sized by
// ObjectFile::dataSize.
ObjectFile assembleSTM32Object(const std::string &asmText);

// Like assembleSTM32(), but returns a plain-text FILE/SYM/LINE debug map
// instead of the flash image bytes - see docs/debug-map.md. `symbols` is
// the exact (label, isFunc) list STM32Codegen's own debugSymbols_ collects.
std::string assembleSTM32DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols,
                                  bool allowExternal = false);

}  // namespace rcc
