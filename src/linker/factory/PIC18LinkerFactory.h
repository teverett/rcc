#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for PIC18, with a three-byte carry-correct split patch for the 20-bit
// GOTO/CALL word address, a bounds-checked single-byte patch for data-space addresses, and a
// synthesized entry object, assembled like any other object, that calls each input object's
// global init routine and then `main`.
std::unique_ptr<TargetLinker> makePIC18Linker();

}  // namespace rcc
