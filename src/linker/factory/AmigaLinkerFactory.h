#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for the Amiga (68000, AmigaOS), big-endian, with a synthesized
// `_start` entry object assembled like any other object. Output is a single-hunk AmigaOS
// executable (--format=hunk): see fileformat/amigahunk/AmigaHunkFormat.h.
std::unique_ptr<TargetLinker> makeAmigaLinker();

}  // namespace rcc
