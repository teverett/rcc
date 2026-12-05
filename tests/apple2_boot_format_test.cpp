#include "fileformat/apple2boot/Apple2BootDisk.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

#include "bootloader/apple2/Apple2BootSector.h"

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

rcc::ObjectFile makeObject(uint32_t base, size_t textSize) {
    rcc::ObjectFile obj;
    obj.base = base;
    obj.textBytes.resize(textSize);
    for (size_t i = 0; i < textSize; i++) obj.textBytes[i] = static_cast<uint8_t>(i & 0xFF);
    return obj;
}

constexpr size_t kImageSize = 35 * 16 * 256;

// The real, historical DOS 3.3 sector-skew table, independently duplicated here (not shared with
// Apple2BootDisk.cpp's own copy) so this test actually cross-checks the writer's own table rather
// than trivially agreeing with whatever it happens to contain - see Apple2BootDisk.h's own header
// comment for why this permutation exists at all (MAME's own GCR encoder applies it when turning
// this flat file into a track, so the writer has to counteract it).
constexpr uint32_t kSkewTable[16] = {0, 7, 14, 6, 13, 5, 12, 4, 11, 3, 10, 2, 9, 1, 8, 15};

// A small program's image is the full 35-track size; byte 0 is the real Disk II boot ROM's own
// sector-count prefix (confirmed this session via py65 disassembly of a real 341-0027-a dump -
// see this format's own header comment and docs/known-bugs.md), the boot sector's own code (SEI
// first) starts one byte later at $0801, and the program's own sector 1 lands at file sector
// kSkewTable[1] (7) rather than file sector 1 directly, per the same header comment, with every
// other sector zero-filled.
void testWriterLayoutForSmallProgram() {
    rcc::ObjectFile obj = makeObject(0x2000, 10);
    rcc::Apple2BootDiskWriter writer;
    std::string bytes = writer.write(obj);

    require(bytes.size() == kImageSize, "image size should be exactly 35*16*256 bytes");
    // 10 bytes is 1 data sector; the real ROM's own sector count is that plus this boot sector
    // itself.
    require(static_cast<uint8_t>(bytes[0]) == 2,
            "byte 0 should be the real ROM's own sector-count prefix (1 data sector + 1 for the "
            "boot sector itself)");
    require(static_cast<uint8_t>(bytes[1]) == 0x78, "byte 1 (not byte 0) should be SEI's opcode (0x78)");

    size_t skewedOffset = static_cast<size_t>(kSkewTable[1]) * 256;
    require(bytes.substr(skewedOffset, 10) ==
                std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 10),
            "program sector 1 should land at file sector kSkewTable[1], holding the 10 program "
            "bytes exactly");
    for (size_t i = 256; i < kImageSize; i++) {
        if (i >= skewedOffset && i < skewedOffset + 10) continue;
        require(bytes[i] == '\0',
                "every byte outside the boot sector and the one skewed data sector should stay "
                "zero-filled");
    }
}

// Exactly 15*256 bytes (the full track-0 v1 capacity) is accepted; one byte more is rejected.
// Each program sector k lands at file sector kSkewTable[k], not file sector k itself.
void testWriterAcceptsMaxSizeProgram() {
    rcc::ObjectFile obj = makeObject(0x2000, 15 * 256);
    rcc::Apple2BootDiskWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.size() == kImageSize, "a full 15-sector program should still produce a 35-track image");
    for (uint32_t k = 1; k <= 15; k++) {
        size_t skewedOffset = static_cast<size_t>(kSkewTable[k]) * 256;
        size_t programOffset = static_cast<size_t>(k - 1) * 256;
        require(bytes.substr(skewedOffset, 256) ==
                    std::string(reinterpret_cast<const char *>(obj.textBytes.data() + programOffset), 256),
                "program sector k should land at file sector kSkewTable[k]");
    }
}

// write()'s own skew and read()'s own un-skew (Apple2BootDisk.h's own header comment) are exact
// inverses of each other: writing a program then reading it back recovers the original bytes.
void testWriterReaderRoundTripsThroughSkew() {
    rcc::ObjectFile obj = makeObject(0x2000, 15 * 256);
    rcc::Apple2BootDiskWriter writer;
    rcc::Apple2BootDiskReader reader;
    std::string bytes = writer.write(obj);
    rcc::ObjectFile roundTripped = reader.read(bytes);
    require(roundTripped.textBytes == obj.textBytes,
            "reading back a written image should recover the original program bytes in their "
            "original, unskewed order");
}

void testWriterRejectsOversizedProgram() {
    rcc::ObjectFile obj = makeObject(0x2000, 15 * 256 + 1);
    rcc::Apple2BootDiskWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a program over the track-0-only 15-sector limit");
}

void testBuildApple2BootSectorSize() {
    std::vector<uint8_t> sector = rcc::buildApple2BootSector(0x2000, 5);
    require(sector.size() == 256, "buildApple2BootSector should always return exactly 256 bytes");
}

void testBuildApple2BootSectorRejectsZeroSectors() {
    try {
        rcc::buildApple2BootSector(0x2000, 0);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected sectorCount 0");
}

// The real ROM's own multi-sector-read loop (see this format's own header comment) decides how
// many sectors to read by comparing its own counter against the byte at $0800 - which is this
// sector's own byte 0. It must be sectorCount + 1 (the +1 counting this boot sector itself,
// since the real ROM reads it too, before ever reaching the code this function assembles) for
// every sectorCount in the format's own supported range - get this wrong in either direction and
// the real ROM either stops one data sector short, or hangs forever looking for a sector number
// that was never written (confirmed this session: 0x78, SEI's own opcode landing at byte 0
// before this fix, told the real ROM to read 120 sectors off a 16-sector track).
void testBuildApple2BootSectorByte0IsSectorCountPlusOne() {
    for (uint32_t sectorCount = 1; sectorCount <= 15; sectorCount++) {
        std::vector<uint8_t> sector = rcc::buildApple2BootSector(0x2000, sectorCount);
        require(sector[0] == sectorCount + 1,
                "byte 0 should be sectorCount + 1 for every supported sectorCount");
    }
}

void testBuildApple2BootSectorRejectsTooManySectors() {
    try {
        rcc::buildApple2BootSector(0x2000, 16);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected sectorCount 16 (track 0 only has 15 usable data sectors)");
}

// Confirms the address-field and data-field GCR prologue constants actually made it into the
// generated boot sector as literal bytes, rather than a typo in one of the comparisons. Stored
// reversed (last real byte first) to match searchAddrProlog's/searchDataProlog's own
// counting-down-from-2 scan - see Apple2BootSector.cpp's own addrProlog/dataProlog comment.
void testBootSectorContainsProlog() {
    std::vector<uint8_t> sector = rcc::buildApple2BootSector(0x2000, 5);

    std::vector<uint8_t> addrPrologReversed = {0x96, 0xAA, 0xD5};
    std::vector<uint8_t> dataPrologReversed = {0xAD, 0xAA, 0xD5};
    require(std::search(sector.begin(), sector.end(), addrPrologReversed.begin(), addrPrologReversed.end()) !=
                sector.end(),
            "the address-field prologue D5 AA 96, reversed, should appear somewhere in the boot sector");
    require(std::search(sector.begin(), sector.end(), dataPrologReversed.begin(), dataPrologReversed.end()) !=
                sector.end(),
            "the data-field prologue D5 AA AD, reversed, should appear somewhere in the boot sector");
}

}  // namespace

int main() {
    try {
        testWriterLayoutForSmallProgram();
        testWriterAcceptsMaxSizeProgram();
        testWriterReaderRoundTripsThroughSkew();
        testWriterRejectsOversizedProgram();
        testBuildApple2BootSectorSize();
        testBuildApple2BootSectorByte0IsSectorCountPlusOne();
        testBuildApple2BootSectorRejectsZeroSectors();
        testBuildApple2BootSectorRejectsTooManySectors();
        testBootSectorContainsProlog();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
