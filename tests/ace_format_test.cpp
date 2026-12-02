#include "fileformat/ace/AceFormat.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

rcc::ObjectFile makeObject(uint32_t base, const std::vector<uint8_t> &bytes) {
    rcc::ObjectFile obj;
    obj.base = base;
    obj.textBytes = bytes;
    return obj;
}

// Independent re-implementation of AceFormat.h's own documented header-byte layout and checksum
// rule (type byte, "RCC" padded to 10 bytes, length/start little-endian, 10 bytes of spaces for
// the five unused sysvar fields, then a plain XOR of all 25 bytes) and of the data block's own
// checksum (a plain XOR of the data bytes) - written from the header comment's own spec, not from
// AceFormat.cpp's implementation, so a test against this catches a real implementation bug rather
// than just agreeing with it.
std::string expectedBytes(uint16_t base, const std::vector<uint8_t> &data) {
    std::string header;
    header.push_back(static_cast<char>(0xFF));
    const char *name = "RCC";
    for (size_t i = 0; i < 10; i++) header.push_back(i < 3 ? name[i] : ' ');
    header.push_back(static_cast<char>(data.size() & 0xFF));
    header.push_back(static_cast<char>((data.size() >> 8) & 0xFF));
    header.push_back(static_cast<char>(base & 0xFF));
    header.push_back(static_cast<char>((base >> 8) & 0xFF));
    for (int i = 0; i < 10; i++) header.push_back(' ');

    uint8_t headerChecksum = 0;
    for (unsigned char c : header) headerChecksum ^= c;
    uint8_t dataChecksum = 0;
    for (uint8_t b : data) dataChecksum ^= b;

    std::string out;
    uint16_t headerChunkLen = static_cast<uint16_t>(header.size() + 1);
    out.push_back(static_cast<char>(headerChunkLen & 0xFF));
    out.push_back(static_cast<char>((headerChunkLen >> 8) & 0xFF));
    out += header;
    out.push_back(static_cast<char>(headerChecksum));

    uint16_t dataChunkLen = static_cast<uint16_t>(data.size() + 1);
    out.push_back(static_cast<char>(dataChunkLen & 0xFF));
    out.push_back(static_cast<char>((dataChunkLen >> 8) & 0xFF));
    for (uint8_t b : data) out.push_back(static_cast<char>(b));
    out.push_back(static_cast<char>(dataChecksum));
    return out;
}

// An empty program is still a legal two-chunk file: a 26-byte header chunk (file length 0) and a
// 1-byte data chunk holding only its own checksum (the XOR of zero bytes, 0x00).
void testEmptyProgramIsByteExact() {
    rcc::ObjectFile obj = makeObject(0x8000, {});
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes == expectedBytes(0x8000, {}), "empty program didn't match the expected byte-exact layout");
    require(bytes.size() == 31, "empty program should be exactly 31 bytes (2+26+2+1)");
    require(static_cast<uint8_t>(bytes[0]) == 26 && bytes[1] == 0, "header chunk length prefix should be 26");
}

// A short payload is byte-exact against the documented header layout and the XOR checksum rule,
// including a non-trivial checksum value in both blocks.
void testShortProgramIsByteExact() {
    rcc::ObjectFile obj = makeObject(0x9000, {0xAA, 0x55, 0x01});
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    std::string expected = expectedBytes(0x9000, {0xAA, 0x55, 0x01});
    require(bytes == expected, "short program didn't match the expected byte-exact layout");
    // Cross-check the two checksum bytes directly, computed straight from the spec in this test's
    // own words (not by re-deriving expectedBytes()): header covers type..sysvars (0x1E here),
    // data covers the three payload bytes (0xAA^0x55^0x01 = 0xFE).
    require(static_cast<uint8_t>(bytes[27]) == 0x1E, "header checksum should be 0x1E");
    require(static_cast<uint8_t>(bytes[bytes.size() - 1]) == 0xFE, "data checksum should be 0xFE");
}

// The header's file-type byte is always the non-zero "bytes file" marker (0xFF) this writer uses,
// never the dictionary-save marker (0).
void testFileTypeByteIsBytesFile() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01});
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(static_cast<uint8_t>(bytes[2]) == 0xFF, "file-type byte should be the bytes-file marker 0xFF");
}

// The filename field is always "RCC" padded with spaces to 10 bytes.
void testFilenameFieldIsPadded() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01});
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.substr(3, 10) == "RCC       ", "filename field should be 'RCC' padded with 7 spaces");
}

// The five unused sysvar fields (current word, CURRENT, CONTEXT, VOCLNK, STKBOT) are always
// filled with spaces, per the spec's own wording for an unused field.
void testUnusedSysvarFieldsAreSpaces() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01});
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.substr(2 + 15, 10) == "          ", "the five sysvar fields should all be spaces");
}

// A single-byte program produces the smallest non-empty data chunk: length 2 (1 byte plus its own
// checksum).
void testSingleByteProgram() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x42});
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    size_t dataChunkStart = 2 + 26;
    require(static_cast<uint8_t>(bytes[dataChunkStart]) == 2 && bytes[dataChunkStart + 1] == 0,
            "single-byte program's data chunk length prefix should be 2");
    require(static_cast<uint8_t>(bytes[dataChunkStart + 2]) == 0x42, "data byte should be preserved");
    require(static_cast<uint8_t>(bytes[dataChunkStart + 3]) == 0x42, "single-byte checksum equals that byte");
}

// A program at the top of the address space (base + length == 0x10000 exactly) is still legal.
void testProgramAtTopOfAddressSpace() {
    std::vector<uint8_t> data(0x100, 0x55);
    rcc::ObjectFile obj = makeObject(0xFF00, data);
    rcc::AceFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes == expectedBytes(0xFF00, data), "program at the top of the address space didn't match");
}

void testWriterRejectsBaseBeyond16Bits() {
    rcc::ObjectFile obj = makeObject(0x10000, {0x01});
    rcc::AceFormatWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a load address that doesn't fit in 16 bits");
}

void testWriterRejectsOverflowPastEndOfAddressSpace() {
    rcc::ObjectFile obj = makeObject(0xFFFE, {0x01, 0x02, 0x03, 0x04});
    rcc::AceFormatWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a program that runs past address 0xFFFF");
}

// Writing then reading back reproduces the original load address and bytes exactly.
void testRoundTrip() {
    std::vector<uint8_t> data;
    for (int i = 0; i < 37; i++) data.push_back(static_cast<uint8_t>(i * 7 + 3));
    rcc::ObjectFile obj = makeObject(0xA000, data);
    rcc::AceFormatWriter writer;
    rcc::AceFormatReader reader;
    rcc::ObjectFile back = reader.read(writer.write(obj));
    require(back.base == obj.base, "round trip lost the load address");
    require(back.textBytes == obj.textBytes, "round trip lost the program bytes");
}

// Round trip also holds for the empty-program boundary case.
void testRoundTripEmptyProgram() {
    rcc::ObjectFile obj = makeObject(0x8000, {});
    rcc::AceFormatWriter writer;
    rcc::AceFormatReader reader;
    rcc::ObjectFile back = reader.read(writer.write(obj));
    require(back.base == 0x8000, "round trip of an empty program lost the load address");
    require(back.textBytes.empty(), "round trip of an empty program should read back zero payload bytes");
}

void testReaderRejectsTruncatedHeaderLengthPrefix() {
    rcc::AceFormatReader reader;
    try {
        reader.read(std::string(1, '\x1A'));
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a file with no room for the header chunk's length prefix");
}

void testReaderRejectsWrongHeaderChunkLength() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01});
    std::string bytes = rcc::AceFormatWriter().write(obj);
    bytes[0] = 25;  // claim a 25-byte header chunk instead of the required 26
    rcc::AceFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a header chunk whose length isn't 26");
}

void testReaderRejectsTruncatedHeaderChunk() {
    rcc::AceFormatReader reader;
    std::string bytes = "\x1A\x00";
    bytes += std::string(10, '\0');  // far short of the 26 bytes the length prefix promises
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a file truncated inside the header chunk");
}

void testReaderRejectsBadHeaderChecksum() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01});
    std::string bytes = rcc::AceFormatWriter().write(obj);
    bytes[2 + 25] = static_cast<char>(static_cast<uint8_t>(bytes[2 + 25]) ^ 0xFF);
    rcc::AceFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a header chunk with a wrong checksum");
}

void testReaderRejectsBadDataChecksum() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01, 0x02});
    std::string bytes = rcc::AceFormatWriter().write(obj);
    bytes[bytes.size() - 1] = static_cast<char>(static_cast<uint8_t>(bytes[bytes.size() - 1]) ^ 0xFF);
    rcc::AceFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a data chunk with a wrong checksum");
}

void testReaderRejectsDataChunkLengthMismatch() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01, 0x02, 0x03});
    std::string bytes = rcc::AceFormatWriter().write(obj);
    size_t dataChunkStart = 2 + 26;
    bytes[dataChunkStart] = 5;  // header says file length 3 (data chunk length 4); claim 5 instead
    rcc::AceFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a data chunk length that disagrees with the header");
}

void testReaderRejectsTruncatedDataChunk() {
    rcc::ObjectFile obj = makeObject(0x8000, {0x01, 0x02, 0x03});
    std::string bytes = rcc::AceFormatWriter().write(obj);
    bytes.resize(bytes.size() - 2);  // drop the last two bytes of the data chunk
    rcc::AceFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a file truncated inside the data chunk");
}

}  // namespace

int main() {
    try {
        testEmptyProgramIsByteExact();
        testShortProgramIsByteExact();
        testFileTypeByteIsBytesFile();
        testFilenameFieldIsPadded();
        testUnusedSysvarFieldsAreSpaces();
        testSingleByteProgram();
        testProgramAtTopOfAddressSpace();
        testWriterRejectsBaseBeyond16Bits();
        testWriterRejectsOverflowPastEndOfAddressSpace();
        testRoundTrip();
        testRoundTripEmptyProgram();
        testReaderRejectsTruncatedHeaderLengthPrefix();
        testReaderRejectsWrongHeaderChunkLength();
        testReaderRejectsTruncatedHeaderChunk();
        testReaderRejectsBadHeaderChecksum();
        testReaderRejectsBadDataChecksum();
        testReaderRejectsDataChunkLengthMismatch();
        testReaderRejectsTruncatedDataChunk();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
