#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for the MSP430X, with `kMsp430xRelocAbs16` patched via the shared
// RelocKinds::patchAbs16 and `kMsp430xRelocRel16` via this file's own PC-relative patcher,
// plus a synthesized `_start` entry object assembled like any other object.
std::unique_ptr<TargetLinker> makeMsp430xLinker();

}  // namespace rcc
