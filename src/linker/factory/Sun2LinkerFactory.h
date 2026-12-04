#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for the Sun-2 (68010, Multibus), big-endian, with a synthesized
// `_start` entry object assembled like any other object.
std::unique_ptr<TargetLinker> makeSun2Linker();

}  // namespace rcc
