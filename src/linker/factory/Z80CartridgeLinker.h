#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "linker/Linker.h"

namespace rcc {

// What a Z80 cartridge target whose program runs from ROM tells makeZ80CartridgeLinker().
struct Z80CartridgeLayout {
    std::string machineName;           // for the RAM-overflow error message
    uint32_t baseAddress = 0;          // where the cartridge's first byte sits in the CPU's map
    uint32_t ramBase = 0;              // first RAM byte for globals and scratch cells
    uint32_t ramDataLimit = 0;         // first RAM byte globals may not reach (the stack's area)
    // The entry object's text after its `org`, given the `call` lines that run each object's
    // RAM-initializer routine.
    std::function<std::string(const std::string &initCalls)> entryAsm;
    std::vector<std::string> outputFormats;
};

// A linker for a Z80 cartridge built by a cartridge Z80Codegen variant: the entry object is
// `layout.entryAsm` assembled at `layout.baseAddress`, followed by the shared scratch cells
// (kZ80SharedCellsAsm) reserved as `ram` labels; every object's `ram` storage is placed from
// `layout.ramBase`; every object's kZ80RamInitLabel routine is renamed per object and called by
// the entry sequence, in object order, before `main`; and the link fails when that RAM would run
// past `layout.ramDataLimit`.
std::unique_ptr<TargetLinker> makeZ80CartridgeLinker(Z80CartridgeLayout layout);

}  // namespace rcc
