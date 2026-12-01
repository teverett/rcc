#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Linker for the MCS-51 family (8051/8052/8031/8032): a GenericLinker whose synthesized `_start`
// entry object sets SP, owns the frame stack, and calls every input object's global-initializer
// routine (each object's `__init`, renamed per object so they don't collide) before `main`.
std::unique_ptr<TargetLinker> makeMCS51Linker();

}  // namespace rcc
