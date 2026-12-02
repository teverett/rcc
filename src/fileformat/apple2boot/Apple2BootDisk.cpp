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

    size_t programOffset = kSectorSize;  // track 0, sector 1
    std::copy(obj.textBytes.begin(), obj.textBytes.end(), image.begin() + static_cast<long>(programOffset));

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
    size_t programOffset = kSectorSize;
    obj.textBytes.assign(bytes.begin() + static_cast<long>(programOffset),
                          bytes.begin() + static_cast<long>(programOffset + kMaxProgramBytes));
    return obj;
}

}  // namespace rcc
