#pragma once

#include <cstdint>
#include <memory>

#include "codegen/armm/ArmMAssembler.h"
#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for cortex-m3/m4/m7/cortex-m33 (ARMv7-M Thumb/Thumb-2, and its ARMv8-M
// Mainline non-secure superset - see ArmMCodegen.h): MovWLo/MovTHi for `MOVW`/`MOVT`'s
// non-contiguous imm4:i:imm3:imm8 split, and Branch for `BL`/wide-`B`'s scrambled
// S:I1:I2:imm10:imm11 field, are patched by local functions here rather than the shared
// RelocKinds.
//
// `includeUf2` adds `uf2` (RP2350's native flash-programming format - see Uf2Format.h) to the
// output formats; only `--target=cortex-m33`'s own makeLinker() branch in main.cpp passes true,
// since `uf2`'s family-ID word names the RP2350 chip specifically, not a bare ARMv7-M core.
//
// `baseAddress` defaults to `kArmMBaseAddress`; `--target=cortex-m33 --base=...` overrides it
// (see main.cpp's own `--base` allowlist) so a linked program can be placed at RP2350's real
// flash XIP base (0x10000000) for `--format=uf2`.
std::unique_ptr<TargetLinker> makeArmMLinker(bool includeUf2 = false, uint32_t baseAddress = kArmMBaseAddress);

}  // namespace rcc
