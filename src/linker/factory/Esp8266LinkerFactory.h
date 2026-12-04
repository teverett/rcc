#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for esp8266 (Xtensa LX106, call0 ABI), with a local patcher for
// `call0`'s 18-bit PC-relative field and a synthesized `_start` entry object (zeroes all of
// DRAM, calls `fn_main`) assembled like any other object. Under `--link`, a linked object's own
// nonzero global initializers aren't copied into DRAM by this entry sequence - only the single-
// file, non-`--link` compile path does that (see Esp8266Codegen.h and docs/known-bugs.md).
std::unique_ptr<TargetLinker> makeEsp8266Linker();

}  // namespace rcc
