#include "PcBiosBootDisk.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include "bootloader/i386pcbios/PcBiosBootSector.h"

namespace rcc {

namespace {
constexpr size_t kSectorSize = 512;
constexpr uint32_t kSectorsPerTrack = 18;
constexpr uint32_t kHeads = 2;
constexpr uint32_t kCylinders = 80;
constexpr size_t kImageSize = kCylinders * kHeads * kSectorsPerTrack * kSectorSize;  // 1,474,560 bytes
constexpr size_t kMaxProgramBytes = 17 * kSectorSize;                               // cylinder 0, head 0, sectors 2-18
constexpr uint32_t kMaxBase = 0xFFFF;
}  // namespace

std::string PcBiosBootDiskWriter::write(const ObjectFile &obj) const {
    if (obj.base > kMaxBase) {
        throw std::runtime_error("PcBiosBootDisk: base address " + std::to_string(obj.base) +
                                  " does not fit in 16 bits (the boot sector's INT 13h buffer offset and "
                                  "far-jump offset are both 16-bit)");
    }
    if (obj.textBytes.size() > kMaxProgramBytes) {
        throw std::runtime_error("PcBiosBootDisk: program (" + std::to_string(obj.textBytes.size()) +
                                  " bytes) doesn't fit this format's cylinder-0/head-0-only, " +
                                  std::to_string(kMaxProgramBytes) + "-byte v1 limit");
    }

    uint32_t sectorCount =
        static_cast<uint32_t>((obj.textBytes.size() + kSectorSize - 1) / kSectorSize);
    if (sectorCount == 0) sectorCount = 1;  // an empty program still gets one (zero-filled) sector

    std::vector<uint8_t> bootSector = buildPcBiosBootSector(obj.base, sectorCount);

    std::string image(kImageSize, '\0');
    std::copy(bootSector.begin(), bootSector.end(), image.begin());

    size_t programOffset = kSectorSize;  // cylinder 0, head 0, sector 2
    std::copy(obj.textBytes.begin(), obj.textBytes.end(), image.begin() + static_cast<long>(programOffset));

    return image;
}

ObjectFile PcBiosBootDiskReader::read(const std::string &bytes) const {
    if (bytes.size() < kImageSize) {
        throw std::runtime_error("PcBiosBootDisk: input is shorter than the full 1.44MB floppy image");
    }

    // Lossy, diagnostic-only: `obj.base` lives in the boot sector's own machine code (the INT
    // 13h buffer offset and far-jump offset immediates), not in any header field this reader
    // could parse back out, so this just hands back every byte of the cylinder-0/head-0 program
    // window (sectors 2-18) with `base` left at 0.
    ObjectFile obj;
    obj.base = 0;
    size_t programOffset = kSectorSize;
    obj.textBytes.assign(bytes.begin() + static_cast<long>(programOffset),
                          bytes.begin() + static_cast<long>(programOffset + kMaxProgramBytes));
    return obj;
}

}  // namespace rcc
