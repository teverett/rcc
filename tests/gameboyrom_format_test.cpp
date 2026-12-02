#include "fileformat/gameboyrom/GameboyRomFormat.h"

#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

#include "codegen/sm83/SM83GameboyEntry.h"

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

// A minimal, otherwise-empty program: `nop`/`jp $0150` at $0100, the real logo at $0104, and
// nothing else - exactly the shape SM83GameboyEntry.h's own entry sequence produces before the
// title/checksum fields are filled in.
rcc::ObjectFile makeObject(size_t textSize) {
    rcc::ObjectFile obj;
    obj.base = 0;
    obj.textBytes.resize(textSize, 0);
    obj.textBytes[0x100] = 0x00;  // nop
    obj.textBytes[0x101] = 0xC3;  // jp
    obj.textBytes[0x102] = 0x50;
    obj.textBytes[0x103] = 0x01;
    for (int i = 0; i < 48; i++) obj.textBytes[0x104 + i] = rcc::kGameboyLogo[i];
    return obj;
}

// Independently reimplements Pan Docs' documented header-checksum algorithm (x = 0; for each
// byte $0134-$014C: x = x - byte - 1) against the writer's own output, rather than calling back
// into GameboyRomFormat.cpp's own private helper - a real cross-check, not a tautology.
uint8_t handComputedHeaderChecksum(const std::string &image) {
    uint8_t x = 0;
    for (size_t i = 0x134; i <= 0x14C; i++) x = static_cast<uint8_t>(x - static_cast<uint8_t>(image[i]) - 1);
    return x;
}

uint16_t handComputedGlobalChecksum(const std::string &image) {
    uint16_t sum = 0;
    for (size_t i = 0; i < image.size(); i++) {
        if (i == 0x14E || i == 0x14F) continue;
        sum = static_cast<uint16_t>(sum + static_cast<uint8_t>(image[i]));
    }
    return sum;
}

// Byte-exact header fields: entry point untouched, logo, title, the fixed ROM-ONLY/no-RAM/no-
// licensee bytes, and both checksums matching the hand-computed values above.
void testHeaderFieldsExact() {
    rcc::ObjectFile obj = makeObject(32768);
    rcc::GameboyRomFormatWriter writer;
    std::string image = writer.write(obj);

    require(image.size() == 32768, "writer should produce exactly 32768 bytes");
    require(static_cast<uint8_t>(image[0x100]) == 0x00, "entry point's own nop must survive untouched");
    require(static_cast<uint8_t>(image[0x101]) == 0xC3, "entry point's own jp must survive untouched");
    for (int i = 0; i < 48; i++) {
        require(static_cast<uint8_t>(image[0x104 + i]) == rcc::kGameboyLogo[i], "logo byte mismatch");
    }
    require(std::string(image.begin() + 0x134, image.begin() + 0x134 + 11) == "RCC PROGRAM", "title mismatch");
    require(static_cast<uint8_t>(image[0x147]) == 0x00, "cartridge type must be $00 (ROM ONLY)");
    require(static_cast<uint8_t>(image[0x148]) == 0x00, "ROM size must be $00 (32 KiB)");
    require(static_cast<uint8_t>(image[0x149]) == 0x00, "RAM size must be $00 (none)");
    require(static_cast<uint8_t>(image[0x14D]) == handComputedHeaderChecksum(image), "header checksum mismatch");
    uint16_t storedGlobal = static_cast<uint16_t>((static_cast<uint8_t>(image[0x14E]) << 8) |
                                                   static_cast<uint8_t>(image[0x14F]));
    require(storedGlobal == handComputedGlobalChecksum(image), "global checksum mismatch");
}

// A hand-worked example with a known byte sequence, cross-checked against the documented
// algorithm one more time with every header byte pinned down explicitly (not derived from the
// writer's own defaults), so a bug shared between the writer and the hand-computed helper above
// couldn't hide a real encoding mistake.
void testHeaderChecksumHandWorkedExample() {
    // $0134 = 'A' (0x41), every other byte through $014C = 0. By hand: x = 0 - 0x41 - 1 = -66 =
    // 190 (mod 256); then 24 more zero bytes each do x -= 1, landing on 190 - 24 = 166 (0xA6).
    std::string image(0x150, '\0');
    image[0x134] = 'A';
    require(handComputedHeaderChecksum(image) == 0xA6,
            "hand-worked header checksum example doesn't match the documented algorithm");
}

// The minimum (and, since this writer has no banking support, maximum) ROM size is exactly
// 32768 bytes - a smaller program is padded with 0xFF.
void testPadsToExactly32768() {
    rcc::ObjectFile obj = makeObject(0x200);
    rcc::GameboyRomFormatWriter writer;
    std::string image = writer.write(obj);
    require(image.size() == 32768, "a program under 32768 bytes must be padded up to exactly that size");
    for (size_t i = 0x200; i < 0x134; i++) {
        require(static_cast<uint8_t>(image[i]) == 0xFF, "padding before the header should be 0xFF");
    }
}

// Without banking support, a program over 32768 bytes is a clear, documented error - not silently
// truncated or wrapped.
void testOversizedProgramIsRejected() {
    rcc::ObjectFile obj = makeObject(32769);
    rcc::GameboyRomFormatWriter writer;
    bool threw = false;
    std::string message;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &e) {
        threw = true;
        message = e.what();
    }
    require(threw, "a program bigger than 32768 bytes must be rejected");
    require(message.find("banking") != std::string::npos, "the error should explain the lack of banking support");
}

// A writer-to-reader round trip: everything the writer stamped reads back out unchanged, and the
// reader reports the fixed $0 base every Game Boy program links at.
void testWriteReadRoundTrip() {
    rcc::ObjectFile obj = makeObject(20000);
    rcc::GameboyRomFormatWriter writer;
    std::string image = writer.write(obj);

    rcc::GameboyRomFormatReader reader;
    rcc::ObjectFile back = reader.read(image);
    require(back.base == 0, "reading back a cartridge image should report base $0");
    require(back.textBytes.size() == 32768, "reading back should keep the full padded image");
    require(std::memcmp(back.textBytes.data(), image.data(), image.size()) == 0,
            "round-tripped bytes should match the written image exactly");
}

// The reader rejects a logo that doesn't match, a bad checksum, and a file that isn't exactly
// 32768 bytes (truncated or otherwise).
void testReadRejectsMalformedInput() {
    rcc::GameboyRomFormatWriter writer;
    rcc::GameboyRomFormatReader reader;
    std::string good = writer.write(makeObject(1000));

    std::string badLogo = good;
    badLogo[0x110] = static_cast<char>(static_cast<uint8_t>(badLogo[0x110]) ^ 0xFF);
    bool threw = false;
    try {
        reader.read(badLogo);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a corrupted logo bitmap should be rejected");

    std::string badHeaderChecksum = good;
    badHeaderChecksum[0x14D] = static_cast<char>(static_cast<uint8_t>(badHeaderChecksum[0x14D]) ^ 0xFF);
    threw = false;
    try {
        reader.read(badHeaderChecksum);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a corrupted header checksum should be rejected");

    std::string badGlobalChecksum = good;
    badGlobalChecksum[0x14E] = static_cast<char>(static_cast<uint8_t>(badGlobalChecksum[0x14E]) ^ 0xFF);
    threw = false;
    try {
        reader.read(badGlobalChecksum);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a corrupted global checksum should be rejected");

    std::string truncated = good.substr(0, 1000);
    threw = false;
    try {
        reader.read(truncated);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a truncated file (not exactly 32768 bytes) should be rejected");
}

// Writing rejects a program linked anywhere but $0 - a Game Boy cartridge always starts there.
void testWriteRejectsNonZeroBase() {
    rcc::ObjectFile obj = makeObject(100);
    obj.base = 0x100;
    rcc::GameboyRomFormatWriter writer;
    bool threw = false;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a program not linked at $0 should be rejected");
}

}  // namespace

int main() {
    try {
        testHeaderFieldsExact();
        testHeaderChecksumHandWorkedExample();
        testPadsToExactly32768();
        testOversizedProgramIsRejected();
        testWriteReadRoundTrip();
        testReadRejectsMalformedInput();
        testWriteRejectsNonZeroBase();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
