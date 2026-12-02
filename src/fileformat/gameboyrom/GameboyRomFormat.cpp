#include "GameboyRomFormat.h"

#include <cstdint>
#include <cstring>
#include <stdexcept>

#include "codegen/sm83/SM83GameboyEntry.h"

namespace rcc {

namespace {
constexpr size_t kRomSize = 32768;
constexpr size_t kHeaderStart = 0x100;
constexpr size_t kLogoStart = 0x104;
constexpr size_t kTitleStart = 0x134;
constexpr size_t kTitleBytes = 16;
constexpr size_t kHeaderChecksumAt = 0x14D;
constexpr size_t kGlobalChecksumAt = 0x14E;

// No per-program title exists anywhere in this project's IR, so every cartridge carries the same
// fixed one - the same convention Z80ColecoEntry.h's kColecoGameName uses for its own header.
constexpr const char *kGameboyTitle = "RCC PROGRAM";

uint8_t headerChecksum(const std::string &image) {
    uint8_t x = 0;
    for (size_t i = kTitleStart; i < kHeaderChecksumAt; i++) {
        x = static_cast<uint8_t>(x - static_cast<uint8_t>(image[i]) - 1);
    }
    return x;
}

uint16_t globalChecksum(const std::string &image) {
    uint16_t sum = 0;
    for (size_t i = 0; i < image.size(); i++) {
        if (i == kGlobalChecksumAt || i == kGlobalChecksumAt + 1) continue;
        sum = static_cast<uint16_t>(sum + static_cast<uint8_t>(image[i]));
    }
    return sum;
}
}  // namespace

std::string GameboyRomFormatWriter::write(const ObjectFile &obj) const {
    if (obj.base != 0) {
        throw std::runtime_error("GameboyRomFormat: program is linked to run at $" + std::to_string(obj.base) +
                                  ", not $0 - link with --target=sm83-gameboy");
    }
    std::string image(reinterpret_cast<const char *>(obj.textBytes.data()), obj.textBytes.size());
    if (image.size() > kRomSize) {
        throw std::runtime_error("GameboyRomFormat: program (" + std::to_string(image.size()) +
                                  " bytes) is bigger than the 32768-byte \"ROM ONLY\" cartridge size this writer "
                                  "supports - this target has no memory-bank-controller/banking support (see "
                                  "docs/known-bugs.md)");
    }
    if (image.size() < kHeaderStart + 0x50) {
        throw std::runtime_error("GameboyRomFormat: program is too small to hold the cartridge header");
    }
    image.append(kRomSize - image.size(), static_cast<char>(0xFF));

    for (size_t i = 0; i < 48; i++) image[kLogoStart + i] = static_cast<char>(kGameboyLogo[i]);

    for (size_t i = 0; i < kTitleBytes; i++) {
        image[kTitleStart + i] = i < std::strlen(kGameboyTitle) ? kGameboyTitle[i] : static_cast<char>(0);
    }
    image[0x144] = static_cast<char>(0);  // new licensee code, low byte
    image[0x145] = static_cast<char>(0);  // new licensee code, high byte
    image[0x146] = static_cast<char>(0);  // SGB flag
    image[0x147] = static_cast<char>(0);  // cartridge type: ROM ONLY
    image[0x148] = static_cast<char>(0);  // ROM size: 32 KiB
    image[0x149] = static_cast<char>(0);  // RAM size: none
    image[0x14A] = static_cast<char>(1);  // destination code: non-Japanese
    image[0x14B] = static_cast<char>(0);  // old licensee code: none
    image[0x14C] = static_cast<char>(0);  // mask ROM version
    image[kHeaderChecksumAt] = static_cast<char>(headerChecksum(image));
    uint16_t gchk = globalChecksum(image);
    image[kGlobalChecksumAt] = static_cast<char>((gchk >> 8) & 0xFF);
    image[kGlobalChecksumAt + 1] = static_cast<char>(gchk & 0xFF);

    return image;
}

ObjectFile GameboyRomFormatReader::read(const std::string &bytes) const {
    if (bytes.size() != kRomSize) {
        throw std::runtime_error("GameboyRomFormat: " + std::to_string(bytes.size()) +
                                  " bytes isn't the supported cartridge size (32768, \"ROM ONLY\", no banking)");
    }
    for (size_t i = 0; i < 48; i++) {
        if (static_cast<uint8_t>(bytes[kLogoStart + i]) != kGameboyLogo[i]) {
            throw std::runtime_error("GameboyRomFormat: Nintendo logo bitmap at offset " +
                                      std::to_string(kLogoStart) + " doesn't match - a real Game Boy's boot ROM "
                                      "would refuse to run this cartridge");
        }
    }
    if (static_cast<uint8_t>(bytes[kHeaderChecksumAt]) != headerChecksum(bytes)) {
        throw std::runtime_error("GameboyRomFormat: header checksum mismatch at offset " +
                                  std::to_string(kHeaderChecksumAt));
    }
    uint16_t storedGlobal = static_cast<uint16_t>((static_cast<uint8_t>(bytes[kGlobalChecksumAt]) << 8) |
                                                   static_cast<uint8_t>(bytes[kGlobalChecksumAt + 1]));
    if (storedGlobal != globalChecksum(bytes)) {
        throw std::runtime_error("GameboyRomFormat: global checksum mismatch at offset " +
                                  std::to_string(kGlobalChecksumAt));
    }

    ObjectFile obj;
    obj.base = 0;
    obj.textBytes.assign(bytes.begin(), bytes.end());
    return obj;
}

}  // namespace rcc
