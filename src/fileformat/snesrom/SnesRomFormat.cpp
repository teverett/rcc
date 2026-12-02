#include "SnesRomFormat.h"

#include <cstdint>
#include <stdexcept>

namespace rcc {

namespace {
constexpr uint32_t kBase = 0x8000;
constexpr size_t kBankSize = 32768;     // one LoROM bank, mapped at $8000-$FFFF
constexpr size_t kHeaderOffset = 0x7FC0;
constexpr size_t kCodeLimit = kHeaderOffset;  // 32704 bytes available for obj.textBytes
// $FFDC-$FFDF: 2-byte checksum complement, then the 2-byte checksum itself.
constexpr size_t kComplementOffset = kHeaderOffset + 28;
constexpr size_t kChecksumOffset = kHeaderOffset + 30;
constexpr size_t kResetVectorOffset = 0x7FFC;

constexpr const char *kTitle = "RCC SNES PROGRAM     ";  // exactly 21 characters, space-padded

uint16_t readLE16(const std::string &bytes, size_t off) {
    return static_cast<uint8_t>(bytes[off]) | (static_cast<uint16_t>(static_cast<uint8_t>(bytes[off + 1])) << 8);
}

// The documented SNES checksum: the 16-bit wraparound sum of every byte in the full bank, with
// the checksum/complement field itself (the 4 bytes at kComplementOffset..kChecksumOffset+1)
// treated as zero while summing - see SnesRomFormat.h's own comment.
uint16_t computeChecksum(const std::string &image) {
    uint32_t sum = 0;
    for (size_t i = 0; i < image.size(); i++) {
        if (i >= kComplementOffset && i < kChecksumOffset + 2) continue;
        sum += static_cast<uint8_t>(image[i]);
    }
    return static_cast<uint16_t>(sum & 0xFFFF);
}
}  // namespace

std::string SnesRomFormatWriter::write(const ObjectFile &obj) const {
    if (obj.base != kBase) {
        throw std::runtime_error("SnesRomFormat: base address must be $8000 (LoROM's own fixed bank-0 mapping), "
                                  "got " +
                                  std::to_string(obj.base));
    }
    if (obj.textBytes.size() > kCodeLimit) {
        throw std::runtime_error("SnesRomFormat: program (" + std::to_string(obj.textBytes.size()) +
                                  " bytes) doesn't fit in a 32KB LoROM bank once the 64-byte header and vector "
                                  "table are reserved - no bankswitching support");
    }

    std::string out;
    out.reserve(kBankSize);
    out.append(reinterpret_cast<const char *>(obj.textBytes.data()), obj.textBytes.size());
    out.append(kCodeLimit - obj.textBytes.size(), static_cast<char>(0xFF));

    // Header, $7FC0-$7FDF.
    out.append(kTitle, 21);
    out.push_back(static_cast<char>(0x20));  // map mode: LoROM, slow ROM
    out.push_back(static_cast<char>(0x00));  // cartridge type: ROM only
    out.push_back(static_cast<char>(0x05));  // ROM size: log2(32KB) = 5
    out.push_back(static_cast<char>(0x00));  // RAM size: none
    out.push_back(static_cast<char>(0x01));  // country: USA/NTSC (this format's fixed default)
    out.push_back(static_cast<char>(0x00));  // licensee: unregistered (homebrew)
    out.push_back(static_cast<char>(0x00));  // version 1.0
    out.append(4, static_cast<char>(0x00));  // checksum complement + checksum, filled in below

    // Reserved + vectors, $7FE0-$7FFF - every real vector points at obj.base (see
    // SnesRomFormat.h); the one genuinely unused slot in each table ($FFEC, $FFF6) stays zero,
    // matching the real hardware memory map exactly rather than aliasing it to obj.base too.
    auto appendVector = [&](bool real) {
        if (real) {
            out.push_back(static_cast<char>(obj.base & 0xFF));
            out.push_back(static_cast<char>((obj.base >> 8) & 0xFF));
        } else {
            out.append(2, static_cast<char>(0x00));
        }
    };
    out.append(4, static_cast<char>(0x00));
    for (bool real : {true, true, true, true, false, true}) appendVector(real);  // native: COP, BRK,
                                                                                   // ABORT, NMI, -, IRQ
    out.append(4, static_cast<char>(0x00));
    for (bool real : {true, false, true, true, true, true}) appendVector(real);  // emulation: COP, -,
                                                                                   // ABORT, NMI, RESET, IRQ/BRK

    uint16_t checksum = computeChecksum(out);
    uint16_t complement = static_cast<uint16_t>(checksum ^ 0xFFFF);
    out[kComplementOffset] = static_cast<char>(complement & 0xFF);
    out[kComplementOffset + 1] = static_cast<char>((complement >> 8) & 0xFF);
    out[kChecksumOffset] = static_cast<char>(checksum & 0xFF);
    out[kChecksumOffset + 1] = static_cast<char>((checksum >> 8) & 0xFF);
    return out;
}

ObjectFile SnesRomFormatReader::read(const std::string &bytes) const {
    if (bytes.size() != kBankSize) {
        throw std::runtime_error("SnesRomFormat: " + std::to_string(bytes.size()) +
                                  " bytes isn't 32768 bytes (one LoROM bank)");
    }
    uint16_t complement = readLE16(bytes, kComplementOffset);
    uint16_t checksum = readLE16(bytes, kChecksumOffset);
    if (static_cast<uint16_t>(checksum ^ complement) != 0xFFFF) {
        throw std::runtime_error("SnesRomFormat: checksum/complement don't sum to $FFFF - not a valid LoROM header");
    }
    if (computeChecksum(bytes) != checksum) {
        throw std::runtime_error("SnesRomFormat: stored checksum doesn't match the image's own contents");
    }

    ObjectFile obj;
    obj.base = readLE16(bytes, kResetVectorOffset);
    obj.textBytes.assign(bytes.begin(), bytes.begin() + static_cast<long>(kCodeLimit));
    return obj;
}

}  // namespace rcc
