#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for the ns32k backend: four relocation kinds (a little-endian data
// double word, a big-endian double-word immediate, and an absolute or PC-relative 4-byte
// displacement), and a synthesized `_start` entry object (set `sp`, `jsr` to fn_main, then idle
// in a `wait` loop) assembled and linked like any other object at the reset address 0.
std::unique_ptr<TargetLinker> makeNS32kLinker();

}  // namespace rcc
