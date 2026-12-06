#include "fileformat/trs80boot/Trs80BootDisk.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include "bootloader/trs80/Trs80BootSector.h"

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

constexpr size_t kSectorSize = 256;
constexpr size_t kImageSize = 35 * 10 * kSectorSize;

// A small program's Model I image is the full 89,600-byte size, starts with the boot sector's
// own DI opcode, and holds the program bytes exactly at track 0, sector 1 (disk offset 256),
// with the rest zero-filled.
void testModel1WriterLayoutForSmallProgram() {
    rcc::ObjectFile obj = makeObject(0x4300, 10);
    rcc::Trs80BootDiskWriter writer(/*isModel3=*/false);
    std::string bytes = writer.write(obj);

    require(bytes.size() == kImageSize, "image size should be exactly 35*10*256 bytes");
    require(static_cast<uint8_t>(bytes[0]) == 0xF3, "byte 0 should be DI's opcode (0xF3)");
    require(bytes.substr(kSectorSize, 10) == std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 10),
            "track 0, sector 1 (disk offset 256) should hold the 10 program bytes exactly");
    for (size_t i = kSectorSize + 10; i < kImageSize; i++) {
        require(bytes[i] == '\0', "every byte past the program's own bytes should be zero");
    }
}

// A Model III image's boot sector sits at track 0, sector 1 (disk offset 256) instead of
// sector 0, and the program starts one sector later, at sector 2 (disk offset 512).
void testModel3WriterLayoutForSmallProgram() {
    rcc::ObjectFile obj = makeObject(0x4400, 10);
    rcc::Trs80BootDiskWriter writer(/*isModel3=*/true);
    std::string bytes = writer.write(obj);

    require(bytes.size() == kImageSize, "image size should be exactly 35*10*256 bytes");
    require(static_cast<uint8_t>(bytes[0]) == 0, "track 0, sector 0 should be left zero-filled (unused) on a Model III disk");
    require(static_cast<uint8_t>(bytes[kSectorSize]) == 0xF3,
            "track 0, sector 1 (disk offset 256) should hold the boot sector's own DI opcode");
    require(bytes.substr(2 * kSectorSize, 10) ==
                std::string(reinterpret_cast<const char *>(obj.textBytes.data()), 10),
            "track 0, sector 2 (disk offset 512) should hold the 10 program bytes exactly");
}

// Model I has 9 usable track-0 sectors (1-9) for the program; Model III has 8 (2-9, since its
// own boot sector takes sector 1 and sector 0 is left unused - see Trs80BootDisk.h).
void testWriterAcceptsMaxSizeProgram() {
    rcc::Trs80BootDiskWriter model1Writer(/*isModel3=*/false);
    std::string m1 = model1Writer.write(makeObject(0x4300, 9 * kSectorSize));
    require(m1.size() == kImageSize, "a full 9-sector Model I program should still produce the full image");

    rcc::Trs80BootDiskWriter model3Writer(/*isModel3=*/true);
    std::string m3 = model3Writer.write(makeObject(0x4400, 8 * kSectorSize));
    require(m3.size() == kImageSize, "a full 8-sector Model III program should still produce the full image");
}

void testWriterRejectsOversizedProgram() {
    rcc::Trs80BootDiskWriter model1Writer(/*isModel3=*/false);
    try {
        model1Writer.write(makeObject(0x4300, 9 * kSectorSize + 1));
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("Model I should have rejected a program over the 9-sector, track-0-only limit");
}

// The boot sector is still running, at its own fixed load address, while it copies the program
// in - $4200-$42FF on a Model I, $4300-$43FF on a Model III (see Trs80BootSector.cpp) - so a
// base address inside that range (even one valid for the other model) must be rejected rather
// than silently producing a disk image whose own boot sector would overwrite itself mid-copy.
void testWriterRejectsOverlappingBase() {
    rcc::Trs80BootDiskWriter model1Writer(/*isModel3=*/false);
    try {
        model1Writer.write(makeObject(0x4200, 10));
    } catch (const std::runtime_error &) {
        rcc::Trs80BootDiskWriter model3Writer(/*isModel3=*/true);
        try {
            model3Writer.write(makeObject(0x4300, 10));
        } catch (const std::runtime_error &) {
            return;
        }
        throw std::runtime_error("Model III should have rejected a base address ($4300) inside its own boot "
                                  "sector's load range");
    }
    throw std::runtime_error("Model I should have rejected a base address ($4200) inside its own boot sector's "
                              "load range");
}

void testWriterRejectsBaseOver16Bits() {
    rcc::Trs80BootDiskWriter writer(/*isModel3=*/false);
    try {
        writer.write(makeObject(0x10000, 10));
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a base address that doesn't fit in 16 bits");
}

void testReaderRoundTripsProgramBytes() {
    rcc::ObjectFile obj = makeObject(0x4300, 100);
    rcc::Trs80BootDiskWriter writer(/*isModel3=*/false);
    std::string bytes = writer.write(obj);

    rcc::Trs80BootDiskReader reader(/*isModel3=*/false);
    rcc::ObjectFile roundTripped = reader.read(bytes);
    require(roundTripped.textBytes.size() >= 100, "read() should hand back at least the original program bytes");
    for (size_t i = 0; i < 100; i++) {
        require(roundTripped.textBytes[i] == obj.textBytes[i], "read() should preserve every program byte exactly");
    }
}

void testBuildTrs80BootSectorSize() {
    std::vector<uint8_t> m1 = rcc::buildTrs80BootSector(rcc::Trs80Model::Model1, 0x4300, 5);
    require(m1.size() == 256, "buildTrs80BootSector should always return exactly 256 bytes (Model I)");
    std::vector<uint8_t> m3 = rcc::buildTrs80BootSector(rcc::Trs80Model::Model3, 0x4300, 5);
    require(m3.size() == 256, "buildTrs80BootSector should always return exactly 256 bytes (Model III)");
}

void testBuildTrs80BootSectorRejectsTooManySectors() {
    try {
        rcc::buildTrs80BootSector(rcc::Trs80Model::Model1, 0x4300, 10);
    } catch (const std::runtime_error &) {
        try {
            rcc::buildTrs80BootSector(rcc::Trs80Model::Model3, 0x4300, 9);
        } catch (const std::runtime_error &) {
            return;
        }
        throw std::runtime_error("Model III should have rejected sectorCount 9 (only 2-9, 8 sectors, are usable)");
    }
    throw std::runtime_error("Model I should have rejected sectorCount 10 (only 1-9, 9 sectors, are usable)");
}

void testBuildTrs80BootSectorRejectsEntryAddressOver16Bits() {
    try {
        rcc::buildTrs80BootSector(rcc::Trs80Model::Model1, 0x10000, 5);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected an entryAddress that doesn't fit in 16 bits");
}

// Confirms the three WD179x-family command bytes this depends on (Restore, Read Sector, Force
// Interrupt - see Trs80BootSector.cpp's own header comment; Restore stands in for a Seek, since
// this format only ever targets track 0) actually made it into the generated boot sector as
// literal bytes.
void testBootSectorContainsFdcCommandBytes() {
    for (rcc::Trs80Model model : {rcc::Trs80Model::Model1, rcc::Trs80Model::Model3}) {
        std::vector<uint8_t> sector = rcc::buildTrs80BootSector(model, 0x4300, 5);
        for (uint8_t commandByte : {uint8_t{0x0B}, uint8_t{0x8C}, uint8_t{0xD0}}) {
            bool found = false;
            for (uint8_t b : sector) {
                if (b == commandByte) {
                    found = true;
                    break;
                }
            }
            require(found, "every one of Restore(0x0B)/ReadSector(0x8C)/ForceInterrupt(0xD0) "
                            "should appear somewhere in the boot sector");
        }
    }
}

}  // namespace

int main() {
    try {
        testModel1WriterLayoutForSmallProgram();
        testModel3WriterLayoutForSmallProgram();
        testWriterAcceptsMaxSizeProgram();
        testWriterRejectsOversizedProgram();
        testWriterRejectsOverlappingBase();
        testWriterRejectsBaseOver16Bits();
        testReaderRoundTripsProgramBytes();
        testBuildTrs80BootSectorSize();
        testBuildTrs80BootSectorRejectsTooManySectors();
        testBuildTrs80BootSectorRejectsEntryAddressOver16Bits();
        testBootSectorContainsFdcCommandBytes();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
