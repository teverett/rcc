#pragma once

#include <cstdint>
#include <vector>

namespace rcc {

// Builds the 512-byte PC BIOS boot sector (track 0, head 0, sector 1) that loads `sectorCount`
// more 512-byte sectors (physical sectors 2..sectorCount+1, sectorCount in [1,17]) from cylinder
// 0, head 0 directly into `entryAddress` via INT 13h, switches to 32-bit protected mode with a
// flat GDT, and jumps there. `entryAddress` must fit in 16 bits (used as both the INT 13h
// destination-buffer offset and the final far jump's offset - see PcBiosBootSector.cpp's own
// header comment for why no 32-bit form is used).
//
// Throws std::runtime_error if sectorCount is outside [1,17], or if entryAddress doesn't fit in
// 16 bits.
std::vector<uint8_t> buildPcBiosBootSector(uint32_t entryAddress, uint32_t sectorCount);

}  // namespace rcc
