#pragma once

#include <memory>

#include "linker/Linker.h"

namespace rcc {

// The `--target=z80-sms` linker: the Game Gear's layout (GameGearLinkerFactory.h) for the Master
// System, which has the same memory map, with the Pause-button counter in the entry sequence's NMI
// handler (Z80SegaEntry.h) and `sms` instead of `gg` as the cartridge format.
std::unique_ptr<TargetLinker> makeSmsLinker();

}  // namespace rcc
