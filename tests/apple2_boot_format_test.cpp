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

// A small program's image is the full 35-track size; byte 0 is the real Disk II boot ROM's own
// sector-count prefix (confirmed this session via py65 disassembly of a real 341-0027-a dump -
// see this format's own header comment and docs/known-bugs.md), the boot sector's own code (SEI
// first) starts one byte later at $0801, and the program bytes land at track 0 sector 1 with the
// rest zero-filled.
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

    require(bytes.substr(256, 10) == std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 10),
            "track 0 sector 1 should hold the 10 program bytes exactly");
    for (size_t i = 266; i < 512; i++) {
        require(bytes[i] == '\0', "the rest of sector 1 past the program's own bytes should be zero");
    }
    for (size_t i = 512; i < bytes.size(); i++) {
        require(bytes[i] == '\0', "every sector past the ones actually used should stay zero-filled");
    }
}

// Exactly 15*256 bytes (the full track-0 v1 capacity) is accepted; one byte more is rejected.
void testWriterAcceptsMaxSizeProgram() {
    rcc::ObjectFile obj = makeObject(0x2000, 15 * 256);
    rcc::Apple2BootDiskWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.size() == kImageSize, "a full 15-sector program should still produce a 35-track image");
    require(bytes.substr(256, 15 * 256) ==
                std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 15 * 256),
            "all 15 data sectors should hold the program bytes exactly");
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
// generated boot sector as literal bytes, rather than a typo in one of the comparisons.
void testBootSectorContainsProlog() {
    std::vector<uint8_t> sector = rcc::buildApple2BootSector(0x2000, 5);

    std::vector<uint8_t> addrProlog = {0xD5, 0xAA, 0x96};
    std::vector<uint8_t> dataProlog = {0xD5, 0xAA, 0xAD};
    require(std::search(sector.begin(), sector.end(), addrProlog.begin(), addrProlog.end()) != sector.end(),
            "the address-field prologue D5 AA 96 should appear somewhere in the boot sector");
    require(std::search(sector.begin(), sector.end(), dataProlog.begin(), dataProlog.end()) != sector.end(),
            "the data-field prologue D5 AA AD should appear somewhere in the boot sector");
}

}  // namespace

int main() {
    try {
        testWriterLayoutForSmallProgram();
        testWriterAcceptsMaxSizeProgram();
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
