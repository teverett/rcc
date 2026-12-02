#include "Uf2Format.h"

#include <cstring>
#include <stdexcept>

namespace rcc {

namespace {
constexpr uint32_t kMagicStart0 = 0x0A324655u;
constexpr uint32_t kMagicStart1 = 0x9E5D5157u;
constexpr uint32_t kMagicEnd = 0x0AB16F30u;
constexpr uint32_t kFlagFamilyIdPresent = 0x00002000u;
constexpr size_t kBlockSize = 512;
constexpr size_t kDataSize = 476;
constexpr uint32_t kPayloadSize = 256;

void pushLE32(std::string &out, uint32_t value) {
    out.push_back(static_cast<char>(value & 0xFF));
    out.push_back(static_cast<char>((value >> 8) & 0xFF));
    out.push_back(static_cast<char>((value >> 16) & 0xFF));
    out.push_back(static_cast<char>((value >> 24) & 0xFF));
}

uint32_t readLE32(const std::string &bytes, size_t at) {
    return static_cast<uint8_t>(bytes[at]) | (static_cast<uint8_t>(bytes[at + 1]) << 8) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 2])) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[at + 3])) << 24);
}
}  // namespace

std::string Uf2FormatWriter::write(const ObjectFile &obj) const {
    const size_t total = obj.textBytes.size();
    const uint32_t numBlocks = total == 0 ? 1 : static_cast<uint32_t>((total + kPayloadSize - 1) / kPayloadSize);

    std::string out;
    out.reserve(static_cast<size_t>(numBlocks) * kBlockSize);

    size_t offset = 0;
    for (uint32_t blockNo = 0; blockNo < numBlocks; ++blockNo) {
        const size_t remaining = total - offset;
        const uint32_t chunk = static_cast<uint32_t>(remaining < kPayloadSize ? remaining : kPayloadSize);

        pushLE32(out, kMagicStart0);
        pushLE32(out, kMagicStart1);
        pushLE32(out, kFlagFamilyIdPresent);
        pushLE32(out, obj.base + static_cast<uint32_t>(offset));
        pushLE32(out, chunk);
        pushLE32(out, blockNo);
        pushLE32(out, numBlocks);
        pushLE32(out, kRp2350FamilyId);

        out.append(reinterpret_cast<const char *>(obj.textBytes.data() + offset), chunk);
        out.append(kDataSize - chunk, '\0');

        pushLE32(out, kMagicEnd);
        offset += chunk;
    }
    return out;
}

ObjectFile Uf2FormatReader::read(const std::string &bytes) const {
    if (bytes.empty() || bytes.size() % kBlockSize != 0) {
        throw std::runtime_error("Uf2Format: file size " + std::to_string(bytes.size()) +
                                  " isn't a nonzero multiple of the 512-byte block size");
    }

    ObjectFile obj;
    const uint32_t numBlocksTotal = static_cast<uint32_t>(bytes.size() / kBlockSize);
    std::vector<bool> seen(numBlocksTotal, false);
    std::vector<std::string> payloads(numBlocksTotal);
    std::vector<uint32_t> targetAddrs(numBlocksTotal);
    bool haveBase = false;

    for (size_t b = 0; b < numBlocksTotal; ++b) {
        size_t at = b * kBlockSize;
        if (readLE32(bytes, at) != kMagicStart0 || readLE32(bytes, at + 4) != kMagicStart1) {
            throw std::runtime_error("Uf2Format: bad start magic in block " + std::to_string(b));
        }
        uint32_t flags = readLE32(bytes, at + 8);
        uint32_t targetAddr = readLE32(bytes, at + 12);
        uint32_t payloadSize = readLE32(bytes, at + 16);
        uint32_t blockNo = readLE32(bytes, at + 20);
        uint32_t numBlocks = readLE32(bytes, at + 24);
        uint32_t familyId = readLE32(bytes, at + 28);

        if (readLE32(bytes, at + kBlockSize - 4) != kMagicEnd) {
            throw std::runtime_error("Uf2Format: bad end magic in block " + std::to_string(b));
        }
        if (payloadSize > kDataSize) {
            throw std::runtime_error("Uf2Format: block " + std::to_string(b) + " payloadSize " +
                                      std::to_string(payloadSize) + " exceeds the 476-byte data area");
        }
        if (!(flags & kFlagFamilyIdPresent)) {
            throw std::runtime_error("Uf2Format: block " + std::to_string(b) + " has no family ID");
        }
        if (familyId != kRp2350FamilyId) {
            throw std::runtime_error("Uf2Format: block " + std::to_string(b) + " family ID 0x" +
                                      std::to_string(familyId) + " isn't the RP2350 Arm-Secure ID");
        }
        if (numBlocks != numBlocksTotal) {
            throw std::runtime_error("Uf2Format: block " + std::to_string(b) + " numBlocks " +
                                      std::to_string(numBlocks) + " doesn't match the file's actual " +
                                      std::to_string(numBlocksTotal) + " blocks");
        }
        if (blockNo >= numBlocksTotal) {
            throw std::runtime_error("Uf2Format: block index " + std::to_string(blockNo) + " out of range");
        }
        if (seen[blockNo]) {
            throw std::runtime_error("Uf2Format: duplicate block index " + std::to_string(blockNo));
        }
        seen[blockNo] = true;
        payloads[blockNo] = bytes.substr(at + 32, payloadSize);
        targetAddrs[blockNo] = targetAddr;
    }

    size_t expectedAddr = 0;
    for (uint32_t b = 0; b < numBlocksTotal; ++b) {
        if (!haveBase) {
            obj.base = targetAddrs[b];
            haveBase = true;
            expectedAddr = targetAddrs[b];
        } else if (targetAddrs[b] != expectedAddr) {
            throw std::runtime_error("Uf2Format: block " + std::to_string(b) +
                                      " target address isn't contiguous with the previous block");
        }
        obj.textBytes.insert(obj.textBytes.end(), payloads[b].begin(), payloads[b].end());
        expectedAddr += payloads[b].size();
    }
    return obj;
}

}  // namespace rcc
