#include "fileformat/uf2/Uf2Format.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

constexpr size_t kBlockSize = 512;
constexpr size_t kDataSize = 476;
constexpr uint32_t kPayloadSize = 256;

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

void pushLE32(std::string &out, uint32_t value) {
    out.push_back(static_cast<char>(value & 0xFF));
    out.push_back(static_cast<char>((value >> 8) & 0xFF));
    out.push_back(static_cast<char>((value >> 16) & 0xFF));
    out.push_back(static_cast<char>((value >> 24) & 0xFF));
}

// Overwrites 4 already-present bytes at `at` in place, for mutating a well-formed block into a
// malformed one without having to rebuild it field by field.
void pushOverwriteLE32(std::string &out, long at, uint32_t value) {
    out[at] = static_cast<char>(value & 0xFF);
    out[at + 1] = static_cast<char>((value >> 8) & 0xFF);
    out[at + 2] = static_cast<char>((value >> 16) & 0xFF);
    out[at + 3] = static_cast<char>((value >> 24) & 0xFF);
}

rcc::ObjectFile makeObject(uint32_t base, size_t textSize) {
    rcc::ObjectFile obj;
    obj.base = base;
    obj.textBytes.resize(textSize);
    for (size_t i = 0; i < textSize; i++) obj.textBytes[i] = static_cast<uint8_t>(i & 0xFF);
    return obj;
}

// Builds the exact bytes a conforming UF2 producer emits for one block, matching the layout
// the UF2 spec (github.com/microsoft/uf2) and this writer both use: 32-byte header, 256-byte
// payload, zero padding out to the 476-byte data area, 4-byte end magic.
std::string expectedBlock(uint32_t targetAddr, uint32_t blockNo, uint32_t numBlocks,
                           const std::vector<uint8_t> &payload) {
    std::string block;
    pushLE32(block, 0x0A324655u);
    pushLE32(block, 0x9E5D5157u);
    pushLE32(block, 0x00002000u);
    pushLE32(block, targetAddr);
    pushLE32(block, static_cast<uint32_t>(payload.size()));
    pushLE32(block, blockNo);
    pushLE32(block, numBlocks);
    pushLE32(block, 0xe48bff59u);
    block.append(reinterpret_cast<const char *>(payload.data()), payload.size());
    block.append(kDataSize - payload.size(), '\0');
    pushLE32(block, 0x0AB16F30u);
    return block;
}

// A program under one payload's worth of bytes round-trips to exactly one 512-byte block, with
// the real field layout the UF2 spec defines (verified byte-for-byte, not just by agreeing with
// the implementation).
void testRoundTripSingleBlock() {
    rcc::ObjectFile obj = makeObject(0x10000000, 100);
    rcc::Uf2FormatWriter writer;
    std::string bytes = writer.write(obj);

    require(bytes.size() == kBlockSize, "a 100-byte program should produce exactly one block");
    std::string expected = expectedBlock(0x10000000, 0, 1, obj.textBytes);
    require(bytes == expected, "single-block round trip doesn't match the UF2 spec's byte layout");

    rcc::Uf2FormatReader reader;
    rcc::ObjectFile back = reader.read(bytes);
    require(back.base == obj.base, "round trip lost the target address");
    require(back.textBytes == obj.textBytes, "round trip lost the program bytes");
}

// Exactly one payload's worth (256 bytes) is still one block; one byte over spills into a
// second, verifying the block-count boundary.
void testBlockBoundaries() {
    {
        rcc::ObjectFile obj = makeObject(0x10000000, kPayloadSize);
        rcc::Uf2FormatWriter writer;
        std::string bytes = writer.write(obj);
        require(bytes.size() == kBlockSize, "exactly one payload's worth should still be one block");
        rcc::Uf2FormatReader reader;
        require(reader.read(bytes).textBytes == obj.textBytes, "256-byte round trip lost data");
    }
    {
        rcc::ObjectFile obj = makeObject(0x10000000, kPayloadSize + 1);
        rcc::Uf2FormatWriter writer;
        std::string bytes = writer.write(obj);
        require(bytes.size() == 2 * kBlockSize, "one byte over a payload should spill into a second block");
        rcc::Uf2FormatReader reader;
        rcc::ObjectFile back = reader.read(bytes);
        require(back.base == obj.base && back.textBytes == obj.textBytes, "257-byte round trip lost data");
    }
    {
        // Empty input still produces one (empty-payload) block, and round-trips to no bytes.
        rcc::ObjectFile obj = makeObject(0x10000000, 0);
        rcc::Uf2FormatWriter writer;
        std::string bytes = writer.write(obj);
        require(bytes.size() == kBlockSize, "an empty program should still produce one block");
        rcc::Uf2FormatReader reader;
        require(reader.read(bytes).textBytes.empty(), "empty round trip should stay empty");
    }
}

// A multi-block program's target addresses increase by exactly the payload size, contiguous
// across the whole file; each block's own numBlocks/blockNo pair is checked too.
void testRoundTripMultiBlock() {
    rcc::ObjectFile obj = makeObject(0x10000000, 3 * kPayloadSize - 10);
    rcc::Uf2FormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.size() == 3 * kBlockSize, "3*256-10 bytes should take exactly 3 blocks");

    std::vector<uint8_t> p0(obj.textBytes.begin(), obj.textBytes.begin() + kPayloadSize);
    std::vector<uint8_t> p1(obj.textBytes.begin() + kPayloadSize, obj.textBytes.begin() + 2 * kPayloadSize);
    std::vector<uint8_t> p2(obj.textBytes.begin() + 2 * kPayloadSize, obj.textBytes.end());
    std::string expected = expectedBlock(0x10000000, 0, 3, p0) + expectedBlock(0x10000000 + kPayloadSize, 1, 3, p1) +
                            expectedBlock(0x10000000 + 2 * kPayloadSize, 2, 3, p2);
    require(bytes == expected, "multi-block round trip doesn't match the expected per-block layout");

    rcc::Uf2FormatReader reader;
    rcc::ObjectFile back = reader.read(bytes);
    require(back.base == obj.base && back.textBytes == obj.textBytes, "multi-block round trip lost data");
}

void rejects(const std::string &bytes, const char *why) {
    rcc::Uf2FormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error(std::string("should have rejected: ") + why);
}

void testMalformedInput() {
    rcc::ObjectFile obj = makeObject(0x10000000, 10);
    rcc::Uf2FormatWriter writer;
    std::string good = writer.write(obj);
    require(good.size() == kBlockSize, "setup: expected exactly one good block");

    // Truncated: not a multiple of the block size.
    rejects(good.substr(0, kBlockSize - 1), "file size not a multiple of 512");
    rejects("", "empty file");

    // Bad start magic.
    std::string badStart = good;
    badStart[0] = static_cast<char>(badStart[0] ^ 0xFF);
    rejects(badStart, "corrupted start magic");

    // Bad end magic.
    std::string badEnd = good;
    badEnd[kBlockSize - 1] = static_cast<char>(badEnd[kBlockSize - 1] ^ 0xFF);
    rejects(badEnd, "corrupted end magic");

    // Family-ID-present flag cleared.
    std::string noFamilyFlag = good;
    pushOverwriteLE32(noFamilyFlag, 8, 0);
    rejects(noFamilyFlag, "missing family ID flag");

    // Wrong family ID (e.g. RP2040's, not RP2350's).
    std::string wrongFamily = good;
    pushOverwriteLE32(wrongFamily, 28, 0xe48bff56u);
    rejects(wrongFamily, "wrong family ID (RP2040 instead of RP2350)");

    // payloadSize bigger than the 476-byte data area.
    std::string hugePayload = good;
    pushOverwriteLE32(hugePayload, 16, 500);
    rejects(hugePayload, "payloadSize exceeding the data area");

    // numBlocks inconsistent with the file's actual block count.
    std::string badCount = good;
    pushOverwriteLE32(badCount, 24, 2);
    rejects(badCount, "numBlocks not matching the file's real block count");

    // blockNo out of range.
    std::string badIndex = good;
    pushOverwriteLE32(badIndex, 20, 5);
    rejects(badIndex, "blockNo out of range");

    // Two blocks both claiming blockNo 0.
    std::string duplicate = good + good;
    pushOverwriteLE32(duplicate, 24, 2);
    pushOverwriteLE32(duplicate, 20 + static_cast<long>(kBlockSize), 0);
    // Also fix up numBlocks in the second copy so only blockNo collides.
    pushOverwriteLE32(duplicate, 24 + static_cast<long>(kBlockSize), 2);
    rejects(duplicate, "duplicate block index");

    // Non-contiguous target addresses across blocks.
    rcc::ObjectFile obj2 = makeObject(0x10000000, 300);
    std::string gapBytes = writer.write(obj2);
    pushOverwriteLE32(gapBytes, 12 + static_cast<long>(kBlockSize), 0x10001000u);
    rejects(gapBytes, "non-contiguous target addresses");
}

}  // namespace

int main() {
    try {
        testRoundTripSingleBlock();
        testBlockBoundaries();
        testRoundTripMultiBlock();
        testMalformedInput();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
