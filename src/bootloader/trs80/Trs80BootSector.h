#pragma once

#include <cstdint>
#include <vector>

namespace rcc {

enum class Trs80Model { Model1, Model3 };

// Builds the 256-byte TRS-80 boot sector (track 0, sector 0 on a Model I disk; track 0, sector 1
// on a Model III disk - see Trs80BootSector.cpp's own header comment for why the two models load
// a different sector) that reads `sectorCount` more 256-byte sectors (track 0, sectors
// 1..sectorCount on a Model I disk; track 0, sectors 0,2..sectorCount+1 on a Model III disk)
// directly into `entryAddress` via the floppy disk controller - memory-mapped on a Model I,
// port-mapped on a Model III - and jumps there. `sectorCount` is in [1,9] (track 0 has 10
// sectors; one is this boot sector itself). `entryAddress` must fit in 16 bits.
//
// Throws std::runtime_error if sectorCount is outside [1,9], or if entryAddress doesn't fit in
// 16 bits.
std::vector<uint8_t> buildTrs80BootSector(Trs80Model model, uint32_t entryAddress, uint32_t sectorCount);

}  // namespace rcc
