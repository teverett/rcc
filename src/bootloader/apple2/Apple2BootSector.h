#pragma once

#include <cstdint>
#include <vector>

namespace rcc {

// Builds the 256-byte Apple ][ boot sector (track 0, physical sector 0) that a real Disk II
// controller's own boot PROM loads to `$0800-$08FF` and enters at `$0801` on `PR#6`/power-on
// (see Apple2BootDisk.h's own header comment for the container convention this sector is placed
// into). The generated code replays the Disk II's GCR nibble protocol by hand against slot 6's
// soft switches to pull `sectorCount` more 256-byte sectors - physical sectors 1..sectorCount,
// `sectorCount` in [1,15] - out of track 0 into `entryAddress`, then jumps there.
//
// Throws std::runtime_error if `sectorCount` is outside [1,15], or if the generated code doesn't
// come out to exactly 256 bytes once assembled (a bug in this generator, not a caller error).
std::vector<uint8_t> buildApple2BootSector(uint32_t entryAddress, uint32_t sectorCount);

}  // namespace rcc
