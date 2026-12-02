#include "fileformat/pcbiosboot/PcBiosBootDisk.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

#include "bootloader/i386pcbios/PcBiosBootSector.h"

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

constexpr size_t kImageSize = 80 * 2 * 18 * 512;

// A small program's image is the full 1.44MB size, starts with the boot sector's own CLI
// opcode, ends its first sector with the 0x55 0xAA boot signature, and holds the program bytes
// exactly at cylinder 0/head 0/sector 2 with the rest zero-filled.
void testWriterLayoutForSmallProgram() {
    rcc::ObjectFile obj = makeObject(0x7E00, 10);
    rcc::PcBiosBootDiskWriter writer;
    std::string bytes = writer.write(obj);

    require(bytes.size() == kImageSize, "image size should be exactly 80*2*18*512 bytes");
    require(static_cast<uint8_t>(bytes[0]) == 0xFA, "byte 0 should be CLI's opcode (0xFA)");
    require(static_cast<uint8_t>(bytes[510]) == 0x55 && static_cast<uint8_t>(bytes[511]) == 0xAA,
            "bytes 510-511 should be the mandatory BIOS boot signature 0x55 0xAA");

    require(bytes.substr(512, 10) == std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 10),
            "sector 2 should hold the 10 program bytes exactly");
    for (size_t i = 522; i < 1024; i++) {
        require(bytes[i] == '\0', "the rest of sector 2 past the program's own bytes should be zero");
    }
    for (size_t i = 1024; i < bytes.size(); i++) {
        require(bytes[i] == '\0', "every sector past the ones actually used should stay zero-filled");
    }
}

// Exactly 17*512 bytes (the full cylinder-0/head-0 v1 capacity) is accepted; one byte more is
// rejected.
void testWriterAcceptsMaxSizeProgram() {
    rcc::ObjectFile obj = makeObject(0x7E00, 17 * 512);
    rcc::PcBiosBootDiskWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.size() == kImageSize, "a full 17-sector program should still produce a 1.44MB image");
    require(bytes.substr(512, 17 * 512) ==
                std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 17 * 512),
            "all 17 data sectors should hold the program bytes exactly");
}

void testWriterRejectsOversizedProgram() {
    rcc::ObjectFile obj = makeObject(0x7E00, 17 * 512 + 1);
    rcc::PcBiosBootDiskWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a program over the cylinder-0/head-0-only 17-sector limit");
}

void testWriterRejectsBaseOver16Bits() {
    rcc::ObjectFile obj = makeObject(0x10000, 10);
    rcc::PcBiosBootDiskWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a base address that doesn't fit in 16 bits");
}

void testBuildPcBiosBootSectorSize() {
    std::vector<uint8_t> sector = rcc::buildPcBiosBootSector(0x7E00, 5);
    require(sector.size() == 512, "buildPcBiosBootSector should always return exactly 512 bytes");
}

void testBuildPcBiosBootSectorRejectsZeroSectors() {
    try {
        rcc::buildPcBiosBootSector(0x7E00, 0);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected sectorCount 0");
}

void testBuildPcBiosBootSectorRejectsTooManySectors() {
    try {
        rcc::buildPcBiosBootSector(0x7E00, 18);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected sectorCount 18 (cylinder 0/head 0 only has 17 usable data sectors)");
}

void testBuildPcBiosBootSectorRejectsEntryAddressOver16Bits() {
    try {
        rcc::buildPcBiosBootSector(0x10000, 5);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected an entryAddress that doesn't fit in 16 bits");
}

// Confirms the flat-GDT descriptor bytes and the final far-jump opcode/operand actually made it
// into the generated boot sector as literal bytes, rather than a typo in one of the comparisons.
void testBootSectorContainsGdtAndFarJump() {
    uint32_t entryAddress = 0x7E00;
    std::vector<uint8_t> sector = rcc::buildPcBiosBootSector(entryAddress, 5);

    // Standard 8-byte GDT descriptor layout: limit0:15 (LE), base0:15 (LE), base16:23, access,
    // flags|limit16:19, base24:31 - so the access byte (0x9A/0x92) is followed by the
    // flags/limit-high byte (0xCF), not the other way around.
    std::vector<uint8_t> codeDescriptor = {0xFF, 0xFF, 0x00, 0x00, 0x00, 0x9A, 0xCF, 0x00};
    std::vector<uint8_t> dataDescriptor = {0xFF, 0xFF, 0x00, 0x00, 0x00, 0x92, 0xCF, 0x00};
    require(std::search(sector.begin(), sector.end(), codeDescriptor.begin(), codeDescriptor.end()) !=
                sector.end(),
            "the flat 32-bit code descriptor bytes should appear somewhere in the boot sector");
    require(std::search(sector.begin(), sector.end(), dataDescriptor.begin(), dataDescriptor.end()) !=
                sector.end(),
            "the flat 32-bit data descriptor bytes should appear somewhere in the boot sector");

    std::vector<uint8_t> farJump = {0xEA, static_cast<uint8_t>(entryAddress & 0xFF),
                                     static_cast<uint8_t>((entryAddress >> 8) & 0xFF), 0x08, 0x00};
    require(std::search(sector.begin(), sector.end(), farJump.begin(), farJump.end()) != sector.end(),
            "the far jump (0xEA, entry address low/high, 0x08 0x00) should appear in the boot sector");
}

}  // namespace

int main() {
    try {
        testWriterLayoutForSmallProgram();
        testWriterAcceptsMaxSizeProgram();
        testWriterRejectsOversizedProgram();
        testWriterRejectsBaseOver16Bits();
        testBuildPcBiosBootSectorSize();
        testBuildPcBiosBootSectorRejectsZeroSectors();
        testBuildPcBiosBootSectorRejectsTooManySectors();
        testBuildPcBiosBootSectorRejectsEntryAddressOver16Bits();
        testBootSectorContainsGdtAndFarJump();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
