#include "fileformat/snesrom/SnesRomFormat.h"

#include <iostream>
#include <stdexcept>
#include <string>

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

uint16_t readLE16(const std::string &bytes, size_t off) {
    return static_cast<uint8_t>(bytes[off]) | (static_cast<uint16_t>(static_cast<uint8_t>(bytes[off + 1])) << 8);
}

// A byte sequence independently computed from the publicly documented LoROM header layout and
// checksum algorithm (21-byte title, map mode $20, cartridge type $00, ROM size byte
// log2(32KB)=5, RAM size 0, country $01, licensee $00, version 0, then the checksum/complement
// pair, each the 16-bit wraparound sum of the whole 32768-byte image with that 4-byte field
// itself treated as zero while summing) - not merely "this writer agrees with itself".
void testHandComputedChecksum() {
    rcc::ObjectFile obj = makeObject(0x8000, 1);
    obj.textBytes[0] = 0xAA;
    rcc::SnesRomFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.size() == 32768, "image must be exactly 32768 bytes");
    require(static_cast<uint8_t>(bytes[0]) == 0xAA, "the one program byte is at file offset 0 ($8000)");
    for (size_t i = 1; i < 0x7FC0; i++) {
        require(static_cast<uint8_t>(bytes[i]) == 0xFF, "unused code space is padded with $FF");
    }
    std::string title = bytes.substr(0x7FC0, 21);
    require(title == "RCC SNES PROGRAM     ", "21-byte title field");
    require(static_cast<uint8_t>(bytes[0x7FD5]) == 0x20, "map mode byte: LoROM, slow ROM");
    require(static_cast<uint8_t>(bytes[0x7FD6]) == 0x00, "cartridge type byte: ROM only");
    require(static_cast<uint8_t>(bytes[0x7FD7]) == 0x05, "ROM size byte: log2(32KB) = 5");
    require(static_cast<uint8_t>(bytes[0x7FD8]) == 0x00, "RAM size byte: none");
    require(readLE16(bytes, 0x7FDC) == 0xB5E5, "checksum complement must match the hand-computed value");
    require(readLE16(bytes, 0x7FDE) == 0x4A1A, "checksum must match the hand-computed value");
}

// Every vector (native and emulation alike) points at obj.base - see SnesRomFormat.h's own
// comment on why that's safe here (NMI/IRQ are never enabled by src/rt/snes/snes.c).
void testVectorTable() {
    rcc::ObjectFile obj = makeObject(0x8000, 10);
    rcc::SnesRomFormatWriter writer;
    std::string bytes = writer.write(obj);
    const size_t nativeOffsets[] = {0x7FE4, 0x7FE6, 0x7FE8, 0x7FEA, 0x7FEE};
    for (size_t off : nativeOffsets) {
        require(readLE16(bytes, off) == 0x8000, "a native-mode vector should point at obj.base");
    }
    const size_t emuOffsets[] = {0x7FF4, 0x7FF8, 0x7FFA, 0x7FFC, 0x7FFE};
    for (size_t off : emuOffsets) {
        require(readLE16(bytes, off) == 0x8000, "an emulation-mode vector should point at obj.base");
    }
    for (size_t off : {static_cast<size_t>(0x7FE0), static_cast<size_t>(0x7FEC), static_cast<size_t>(0x7FF0),
                        static_cast<size_t>(0x7FF6)}) {
        require(static_cast<uint8_t>(bytes[off]) == 0x00 && static_cast<uint8_t>(bytes[off + 1]) == 0x00,
                "reserved/unused vector slots are zero");
    }
}

void testRoundTrip() {
    rcc::ObjectFile obj = makeObject(0x8000, 300);
    rcc::SnesRomFormatWriter writer;
    std::string bytes = writer.write(obj);
    rcc::SnesRomFormatReader reader;
    rcc::ObjectFile back = reader.read(bytes);
    require(back.base == 0x8000, "round trip lost the RESET vector's own base address");
    require(back.textBytes.size() == 0x7FC0, "reader should return exactly the code region, not the header");
    for (size_t i = 0; i < 300; i++) {
        require(back.textBytes[i] == obj.textBytes[i], "round trip must preserve every program byte");
    }
    for (size_t i = 300; i < 0x7FC0; i++) {
        require(back.textBytes[i] == 0xFF, "round trip's padding should read back as $FF too");
    }
}

// Boundary cases: an empty program, a program that exactly fills the 32704-byte code region
// (the largest legal one), and one byte over that limit.
void testSizeBoundaries() {
    rcc::SnesRomFormatWriter writer;
    rcc::ObjectFile empty = makeObject(0x8000, 0);
    std::string emptyBytes = writer.write(empty);
    require(emptyBytes.size() == 32768, "an empty program still produces a full 32768-byte image");

    rcc::ObjectFile exact = makeObject(0x8000, 0x7FC0);
    std::string exactBytes = writer.write(exact);
    require(exactBytes.size() == 32768, "a program exactly filling the code region still fits");
    require(static_cast<uint8_t>(exactBytes[0x7FBF]) == static_cast<uint8_t>(0x7FBF & 0xFF),
            "the very last code byte is the program's own, not padding");

    rcc::ObjectFile tooBig = makeObject(0x8000, 0x7FC1);
    try {
        writer.write(tooBig);
        throw std::runtime_error("should have rejected a program one byte over the code region");
    } catch (const std::runtime_error &) {
    }
}

void writerRejects(uint32_t base, size_t textSize, const char *why) {
    rcc::ObjectFile obj = makeObject(base, textSize);
    rcc::SnesRomFormatWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error(std::string("should have rejected: ") + why);
}

void testWriterRejections() {
    writerRejects(0x0000, 10, "a base address other than $8000");
    writerRejects(0x9000, 10, "a base address that isn't LoROM's fixed $8000");
}

void readerRejects(const std::string &bytes, const char *why) {
    rcc::SnesRomFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error(std::string("should have rejected: ") + why);
}

void testReaderRejections() {
    readerRejects(std::string(32767, '\0'), "a size that isn't exactly 32768 bytes");
    readerRejects(std::string(32769, '\0'), "a size that isn't exactly 32768 bytes (too big)");

    // A real image with the checksum deliberately corrupted.
    rcc::ObjectFile obj = makeObject(0x8000, 50);
    rcc::SnesRomFormatWriter writer;
    std::string good = writer.write(obj);
    std::string badChecksum = good;
    badChecksum[0x7FDE] = static_cast<char>(~badChecksum[0x7FDE]);
    readerRejects(badChecksum, "a corrupted checksum");

    std::string badComplement = good;
    badComplement[0x7FDC] = static_cast<char>(~badComplement[0x7FDC]);
    readerRejects(badComplement, "a complement that no longer sums to $FFFF with the checksum");

    // Sanity: the un-corrupted image must still be accepted.
    rcc::SnesRomFormatReader reader;
    reader.read(good);
}

}  // namespace

int main() {
    try {
        testHandComputedChecksum();
        testVectorTable();
        testRoundTrip();
        testSizeBoundaries();
        testWriterRejections();
        testReaderRejections();
        std::cout << "snesrom_format_test: all checks passed\n";
    } catch (const std::exception &error) {
        std::cerr << "snesrom_format_test FAILED: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
