#include "fileformat/esp8266image/Esp8266ImageFormat.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

void put32LE(std::string &out, uint32_t v) {
    out.push_back(static_cast<char>(v & 0xFF));
    out.push_back(static_cast<char>((v >> 8) & 0xFF));
    out.push_back(static_cast<char>((v >> 16) & 0xFF));
    out.push_back(static_cast<char>((v >> 24) & 0xFF));
}

// Builds a well-formed image by hand, directly from the specification (see
// Esp8266ImageFormat.h's own header comment) - independent of Esp8266ImageFormatWriter's own
// code, so the round-trip test below isn't just checking the implementation against itself.
std::string buildImage(const std::vector<std::pair<uint32_t, std::string>> &segments, uint32_t entry,
                        uint8_t flashMode = 0, uint8_t flashSizeFreq = 0) {
    std::string out;
    out.push_back(static_cast<char>(0xE9));
    out.push_back(static_cast<char>(segments.size()));
    out.push_back(static_cast<char>(flashMode));
    out.push_back(static_cast<char>(flashSizeFreq));
    put32LE(out, entry);
    uint8_t checksum = 0xEF;
    for (const auto &[addr, data] : segments) {
        put32LE(out, addr);
        put32LE(out, static_cast<uint32_t>(data.size()));
        out += data;
        for (char c : data) checksum ^= static_cast<uint8_t>(c);
    }
    while ((out.size() % 16) != 15) out.push_back('\0');
    out.push_back(static_cast<char>(checksum));
    return out;
}

void testWriterHeaderFields() {
    rcc::ObjectFile obj;
    obj.base = 0x40100000;
    obj.textBytes = {0x01, 0x02, 0x03, 0x04};
    std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
    require(static_cast<uint8_t>(image[0]) == 0xE9, "magic byte");
    require(static_cast<uint8_t>(image[1]) == 1, "segment count");
    uint32_t entry = static_cast<uint8_t>(image[4]) | (static_cast<uint32_t>(static_cast<uint8_t>(image[5])) << 8) |
                      (static_cast<uint32_t>(static_cast<uint8_t>(image[6])) << 16) |
                      (static_cast<uint32_t>(static_cast<uint8_t>(image[7])) << 24);
    require(entry == 0x40100000u, "entry point equals obj.base");
    uint32_t segAddr = static_cast<uint8_t>(image[8]) | (static_cast<uint32_t>(static_cast<uint8_t>(image[9])) << 8) |
                        (static_cast<uint32_t>(static_cast<uint8_t>(image[10])) << 16) |
                        (static_cast<uint32_t>(static_cast<uint8_t>(image[11])) << 24);
    require(segAddr == 0x40100000u, "segment load address equals obj.base");
    uint32_t segLen = static_cast<uint8_t>(image[12]) | (static_cast<uint32_t>(static_cast<uint8_t>(image[13])) << 8) |
                       (static_cast<uint32_t>(static_cast<uint8_t>(image[14])) << 16) |
                       (static_cast<uint32_t>(static_cast<uint8_t>(image[15])) << 24);
    require(segLen == 4, "segment length");
    require(static_cast<uint8_t>(image[16]) == 0x01 && static_cast<uint8_t>(image[19]) == 0x04, "segment data bytes");
}

void testChecksumExactByte() {
    rcc::ObjectFile obj;
    obj.base = 0;
    obj.textBytes = {0x11, 0x22};
    std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
    // header(8) + segheader(8) + data(2) = 18 bytes; next multiple-of-16-minus-1 is 31, so 13
    // zero padding bytes then the checksum at offset 31 (image.size()==32).
    require(image.size() == 32, "padded-plus-checksum total length");
    uint8_t checksum = static_cast<uint8_t>(image[31]);
    require(checksum == static_cast<uint8_t>(0xEF ^ 0x11 ^ 0x22), "checksum byte value");
    for (size_t i = 18; i < 31; i++) require(image[i] == 0, "padding byte is zero");
}

void testWriterBoundaries() {
    // Empty segment: header(8)+segheader(8)=16 bytes of data-free content, padded up to the
    // next byte-15-mod-16 position (31) plus the checksum byte itself = 32.
    {
        rcc::ObjectFile obj;
        obj.base = 0x40100000;
        std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
        require(image.size() == 32, "empty segment");
    }
    // One byte under a full 16-byte data block (15 bytes): still in the same padded bucket as
    // the empty case (16+15=31 bytes of content, already landing at the checksum position).
    {
        rcc::ObjectFile obj;
        obj.base = 0x40100000;
        obj.textBytes.assign(15, 0xAA);
        std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
        require(image.size() == 32, "one byte under a full block");
    }
    // Exactly one 16-byte block of data (16+16=32 bytes of content) tips into the next bucket.
    {
        rcc::ObjectFile obj;
        obj.base = 0x40100000;
        obj.textBytes.assign(16, 0xAA);
        std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
        require(image.size() == 48, "exact-block case");
    }
    // One byte over a block: still rounds to the same 48-byte bucket as the exact-block case.
    {
        rcc::ObjectFile obj;
        obj.base = 0x40100000;
        obj.textBytes.assign(17, 0xAA);
        std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
        require(image.size() == 48, "one-byte-over-a-block case");
    }
}

void testRoundTrip() {
    rcc::ObjectFile obj;
    obj.base = 0x40101000;
    obj.textBytes = {0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03};
    std::string image = rcc::Esp8266ImageFormatWriter().write(obj);
    rcc::ObjectFile read = rcc::Esp8266ImageFormatReader().read(image);
    require(read.base == obj.base, "round-trip base address");
    require(read.textBytes == obj.textBytes, "round-trip bytes");
}

void testHandBuiltSpecImageReadsBack() {
    std::string image = buildImage({{0x40100000u, std::string("\x01\x02\x03\x04", 4)}}, 0x40100000u);
    rcc::ObjectFile obj = rcc::Esp8266ImageFormatReader().read(image);
    require(obj.base == 0x40100000u, "hand-built image base");
    require(obj.textBytes.size() == 4 && obj.textBytes[0] == 0x01 && obj.textBytes[3] == 0x04,
            "hand-built image data");
}

void testMultipleSegmentsAndEntryPoint() {
    std::string codeSeg(8, '\x11');
    std::string dataSeg(4, '\x22');
    std::string image = buildImage({{0x40100000u, codeSeg}, {0x3FFE8000u, dataSeg}}, 0x40100000u);
    // Every segment's checksum contribution and the header are still validated even though two
    // segments don't convert to an ObjectFile - see Esp8266ImageFormat.h's own header comment.
    bool threw = false;
    std::string message;
    try {
        rcc::Esp8266ImageFormatReader().read(image);
    } catch (const std::runtime_error &e) {
        threw = true;
        message = e.what();
    }
    require(threw, "a 2-segment image shouldn't convert to a single ObjectFile");
    require(message.find("2 segments") != std::string::npos, "the error should name the segment count");
}

void testRejectsTruncated() {
    bool threw = false;
    try {
        rcc::Esp8266ImageFormatReader().read(std::string("\xE9\x01\x00\x00", 4));
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a file shorter than the header should be rejected");
}

void testRejectsBadMagic() {
    std::string image = buildImage({{0, std::string(1, '\0')}}, 0);
    image[0] = static_cast<char>(0x00);
    bool threw = false;
    try {
        rcc::Esp8266ImageFormatReader().read(image);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a bad magic byte should be rejected");
}

void testRejectsBadChecksum() {
    std::string image = buildImage({{0x40100000u, std::string("\x01\x02", 2)}}, 0x40100000u);
    image[image.size() - 1] = static_cast<char>(static_cast<uint8_t>(image[image.size() - 1]) ^ 0xFF);
    bool threw = false;
    try {
        rcc::Esp8266ImageFormatReader().read(image);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a corrupted checksum byte should be rejected");
}

void testRejectsTruncatedSegmentData() {
    std::string image = buildImage({{0x40100000u, std::string(10, '\x01')}}, 0x40100000u);
    image.resize(14);  // cuts off mid-segment-data
    bool threw = false;
    try {
        rcc::Esp8266ImageFormatReader().read(image);
    } catch (const std::runtime_error &) {
        threw = true;
    }
    require(threw, "a file truncated mid-segment-data should be rejected");
}

}  // namespace

int main() {
    try {
        testWriterHeaderFields();
        testChecksumExactByte();
        testWriterBoundaries();
        testRoundTrip();
        testHandBuiltSpecImageReadsBack();
        testMultipleSegmentsAndEntryPoint();
        testRejectsTruncated();
        testRejectsBadMagic();
        testRejectsBadChecksum();
        testRejectsTruncatedSegmentData();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
