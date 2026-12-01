#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds the linker for the stm32 (Cortex-M3/Thumb-2) backend: each object's flash code is laid
// out from kSTM32BaseAddress after a synthesized entry object (the Cortex-M reset vector table,
// then a reset handler that clears SRAM, calls every object's kSTM32InitPrefix routine and then
// fn_main, and halts), and each object's RAM reservation is laid out from kSTM32RamBaseAddress.
// A link whose RAM would run past the end of SRAM is rejected.
std::unique_ptr<TargetLinker> makeSTM32Linker();

}  // namespace rcc
