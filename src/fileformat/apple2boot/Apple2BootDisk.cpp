#include "Apple2BootDisk.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include "bootloader/apple2/Apple2BootSector.h"

namespace rcc {

namespace {
constexpr size_t kSectorSize = 256;
constexpr uint32_t kSectorsPerTrack = 16;
constexpr uint32_t kTracks = 35;
constexpr size_t kImageSize = kTracks * kSectorsPerTrack * kSectorSize;  // 143,360 bytes
constexpr size_t kMaxProgramBytes = 15 * kSectorSize;                    // track 0 sectors 1-15

// The real, historical DOS 3.3 sector-skew table, index = physical sector number: MAME's own
// `a2_16sect_format::load()` (src/lib/formats/ap2_dsk.cpp, `dos_skewing[]`) reads physical
// sector N's data field from this file's own sector `kSkewTable[N]`, not sector N itself - see
// Apple2BootDisk.h's own header comment for why this writer/reader has to counteract that.
// `kSkewTable[0] == 0` (sector 0, the boot sector itself, is untouched by either direction below).
constexpr uint32_t kSkewTable[kSectorsPerTrack] = {0, 7, 14, 6, 13, 5, 12, 4, 11, 3, 10, 2, 9, 1, 8, 15};
}  // namespace

std::string Apple2BootDiskWriter::write(const ObjectFile &obj) const {
    if (obj.textBytes.size() > kMaxProgramBytes) {
        throw std::runtime_error("Apple2BootDisk: program (" + std::to_string(obj.textBytes.size()) +
                                  " bytes) doesn't fit this format's track-0-only, " +
                                  std::to_string(kMaxProgramBytes) + "-byte v1 limit");
    }

    uint32_t sectorCount =
        static_cast<uint32_t>((obj.textBytes.size() + kSectorSize - 1) / kSectorSize);
    if (sectorCount == 0) sectorCount = 1;  // an empty program still gets one (zero-filled) sector

    std::vector<uint8_t> bootSector = buildApple2BootSector(obj.base, sectorCount);

    std::string image(kImageSize, '\0');
    std::copy(bootSector.begin(), bootSector.end(), image.begin());

    // Sector k (1-indexed, k=1..sectorCount) of the program goes to file sector kSkewTable[k],
    // not sector k itself - see Apple2BootDisk.h's own header comment for why.
    for (uint32_t k = 1; k <= sectorCount; k++) {
        size_t srcOffset = static_cast<size_t>(k - 1) * kSectorSize;
        size_t srcLen = std::min(kSectorSize, obj.textBytes.size() - srcOffset);
        size_t dstOffset = static_cast<size_t>(kSkewTable[k]) * kSectorSize;
        std::copy(obj.textBytes.begin() + static_cast<long>(srcOffset),
                  obj.textBytes.begin() + static_cast<long>(srcOffset + srcLen),
                  image.begin() + static_cast<long>(dstOffset));
    }

    return image;
}

ObjectFile Apple2BootDiskReader::read(const std::string &bytes) const {
    if (bytes.size() < kImageSize) {
        throw std::runtime_error("Apple2BootDisk: input is shorter than the full 35-track image");
    }

    // Lossy, diagnostic-only: `obj.base` and the program's real (pre-zero-padding) length are
    // baked into the boot sector's own 6502 code, not recoverable from any header field here, so
    // this just hands back every byte of track 0's own 15-sector program window (sectors 1-15)
    // with `base` left at 0. Callers that need the real base/length have to have kept the
    // ObjectFile that was written, the same limitation ListFormat.h's own `read()` documents (it
    // refuses outright; this format's layout is simple enough that returning something lossy is
    // still useful for inspection).
    ObjectFile obj;
    obj.base = 0;
    obj.textBytes.resize(kMaxProgramBytes);
    // Undoes write()'s own kSkewTable permutation (see Apple2BootDisk.h's own header comment):
    // file sector kSkewTable[k] holds program sector k's own bytes, so program sector k comes
    // from file sector kSkewTable[k], not file sector k itself.
    for (uint32_t k = 1; k <= 15; k++) {
        size_t srcOffset = static_cast<size_t>(kSkewTable[k]) * kSectorSize;
        size_t dstOffset = static_cast<size_t>(k - 1) * kSectorSize;
        std::copy(bytes.begin() + static_cast<long>(srcOffset),
                  bytes.begin() + static_cast<long>(srcOffset + kSectorSize),
                  obj.textBytes.begin() + static_cast<long>(dstOffset));
    }
    return obj;
}

}  // namespace rcc
