#include "Trs80BootDisk.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include "bootloader/trs80/Trs80BootSector.h"

namespace rcc {

namespace {
constexpr size_t kSectorSize = 256;
constexpr uint32_t kSectorsPerTrack = 10;
constexpr uint32_t kTracks = 35;
constexpr size_t kImageSize = kTracks * kSectorsPerTrack * kSectorSize;  // 89,600 bytes
constexpr uint32_t kMaxBase = 0xFFFF;
}  // namespace

std::string Trs80BootDiskWriter::write(const ObjectFile &obj) const {
    if (obj.base > kMaxBase) {
        throw std::runtime_error("Trs80BootDisk: base address " + std::to_string(obj.base) +
                                  " does not fit in 16 bits");
    }

    // The ROM loads the boot sector itself at a fixed address - $4200 on a Model I, $4300 on a
    // Model III (see Trs80BootSector.cpp) - and that code is still running while it copies the
    // rest of the program in, so `obj.base` must not overlap the 256 bytes the boot sector
    // itself occupies there; the program has to start at or after the byte right after it.
    uint32_t bootLoadAddress = isModel3_ ? 0x4300 : 0x4200;
    if (obj.base < bootLoadAddress + 256) {
        throw std::runtime_error("Trs80BootDisk: base address " + std::to_string(obj.base) +
                                  " overlaps the boot sector's own " + std::to_string(bootLoadAddress) + "-" +
                                  std::to_string(bootLoadAddress + 255) + " load address (it's still running " +
                                  "while it copies the program in) - use " + std::to_string(bootLoadAddress + 256) +
                                  " or later");
    }

    Trs80Model model = isModel3_ ? Trs80Model::Model3 : Trs80Model::Model1;
    // Sector 0 holds the boot sector on a Model I disk, sector 1 on a Model III disk (the real
    // ROM's own fixed boot-read convention - see Trs80BootSector.cpp); the program starts at
    // sector 1 (Model I) or sector 2 (Model III) - see Trs80BootSector.h's own comment.
    size_t maxProgramBytes = (isModel3_ ? (kSectorsPerTrack - 2) : (kSectorsPerTrack - 1)) * kSectorSize;
    if (obj.textBytes.size() > maxProgramBytes) {
        throw std::runtime_error("Trs80BootDisk: program (" + std::to_string(obj.textBytes.size()) +
                                  " bytes) doesn't fit this format's track-0-only, " +
                                  std::to_string(maxProgramBytes) + "-byte v1 limit");
    }

    uint32_t sectorCount = static_cast<uint32_t>((obj.textBytes.size() + kSectorSize - 1) / kSectorSize);
    if (sectorCount == 0) sectorCount = 1;  // an empty program still gets one (zero-filled) sector

    std::vector<uint8_t> bootSector = buildTrs80BootSector(model, obj.base, sectorCount);

    std::string image(kImageSize, '\0');
    size_t bootSectorOffset = (isModel3_ ? 1 : 0) * kSectorSize;
    std::copy(bootSector.begin(), bootSector.end(), image.begin() + static_cast<long>(bootSectorOffset));

    size_t programOffset = (isModel3_ ? 2 : 1) * kSectorSize;
    std::copy(obj.textBytes.begin(), obj.textBytes.end(), image.begin() + static_cast<long>(programOffset));

    return image;
}

ObjectFile Trs80BootDiskReader::read(const std::string &bytes) const {
    if (bytes.size() < kImageSize) {
        throw std::runtime_error("Trs80BootDisk: input is shorter than the full 89,600-byte floppy image");
    }

    // Lossy, diagnostic-only - see PcBiosBootDiskReader::read()'s own comment for why: `obj.base`
    // lives in the boot sector's own machine code, not in any header field this reader could
    // parse back out, so this just hands back every byte of the track-0 program window with
    // `base` left at 0.
    ObjectFile obj;
    obj.base = 0;
    size_t programOffset = (isModel3_ ? 2 : 1) * kSectorSize;
    size_t maxProgramBytes = (isModel3_ ? (kSectorsPerTrack - 2) : (kSectorsPerTrack - 1)) * kSectorSize;
    obj.textBytes.assign(bytes.begin() + static_cast<long>(programOffset),
                          bytes.begin() + static_cast<long>(programOffset + maxProgramBytes));
    return obj;
}

}  // namespace rcc
