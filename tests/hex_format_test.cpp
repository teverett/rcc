#include "fileformat/hex/IntelHexFormat.h"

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

// A single-byte program is one 1-byte data record plus the EOF record, byte-exact against the
// checksum formula from the spec: two's complement of (count + addr_hi + addr_lo + type + data).
void testSingleByteRecordIsByteExact() {
    rcc::ObjectFile obj;
    obj.base = 0x0100;
    obj.textBytes = {0x53};
    rcc::IntelHexFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes == ":0101000053AB\n:00000001FF\n", "single-byte record didn't match the expected byte-exact layout");
}

// The exact byte sequence from the MOD-80 Operators Manual's own worked example (`98-003A`,
// monitor `W` command section): three data bytes at address 0001, checksum C5.
void testManualExampleRecord() {
    rcc::ObjectFile obj;
    obj.base = 0x0001;
    obj.textBytes = {0x53, 0xF8, 0xEC};
    rcc::IntelHexFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes.substr(0, 17) == ":0300010053F8ECC5", "didn't reproduce the manual's own worked example record");
}

// A program over 16 bytes splits into more than one data record, each capped at 16 bytes, with
// the second record's address continuing on from the first's.
void testMultipleRecords() {
    rcc::ObjectFile obj = makeObject(0x2000, 20);
    rcc::IntelHexFormatWriter writer;
    std::string bytes = writer.write(obj);
    size_t firstNewline = bytes.find('\n');
    size_t secondNewline = bytes.find('\n', firstNewline + 1);
    require(bytes.substr(0, 9) == ":10200000", "first record header should declare 16 bytes at 0x2000");
    require(bytes.substr(firstNewline + 1, 9) == ":04201000", "second record header should declare the remaining 4 bytes at 0x2010");
    require(bytes.substr(secondNewline + 1) == ":00000001FF\n", "should end with exactly one EOF record");
}

// Writing then reading back reproduces the original load address and bytes exactly, across a
// multi-record program.
void testRoundTrip() {
    rcc::ObjectFile obj = makeObject(0x1000, 37);
    rcc::IntelHexFormatWriter writer;
    rcc::IntelHexFormatReader reader;
    rcc::ObjectFile back = reader.read(writer.write(obj));
    require(back.base == obj.base, "round trip lost the load address");
    require(back.textBytes == obj.textBytes, "round trip lost the program bytes");
}

// An empty program is still a valid EOF-only file; the reader has no data record to take `base`
// from, so it stays at its default.
void testEmptyProgram() {
    rcc::ObjectFile obj = makeObject(0x3000, 0);
    rcc::IntelHexFormatWriter writer;
    std::string bytes = writer.write(obj);
    require(bytes == ":00000001FF\n", "an empty program should write only the EOF record");

    rcc::IntelHexFormatReader reader;
    rcc::ObjectFile back = reader.read(bytes);
    require(back.textBytes.empty(), "empty-program round trip should read back zero payload bytes");
}

void testWriterRejectsOversizedBase() {
    rcc::ObjectFile obj = makeObject(0x10000, 1);
    rcc::IntelHexFormatWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a load address that doesn't fit in 16 bits");
}

void testWriterRejectsOverflowPastEndOfAddressSpace() {
    rcc::ObjectFile obj = makeObject(0xFFFE, 4);
    rcc::IntelHexFormatWriter writer;
    try {
        writer.write(obj);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a program that runs past address 0xFFFF");
}

void testReaderRejectsBadLeadingColon() {
    rcc::IntelHexFormatReader reader;
    try {
        reader.read("0101000053EC\n:00000001FF\n");
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a record with no leading ':'");
}

void testReaderRejectsBadChecksum() {
    rcc::IntelHexFormatReader reader;
    try {
        reader.read(":0101000053ED\n:00000001FF\n");  // last byte EC -> ED
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a record with a wrong checksum");
}

void testReaderRejectsTruncatedRecord() {
    rcc::IntelHexFormatReader reader;
    try {
        reader.read(":0101000053\n");  // declares 1 data byte, checksum byte missing
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected a record shorter than its own declared byte count");
}

void testReaderRejectsMissingEof() {
    rcc::IntelHexFormatReader reader;
    try {
        reader.read(":0101000053EC\n");
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error("should have rejected an input with no EOF record");
}

}  // namespace

int main() {
    try {
        testSingleByteRecordIsByteExact();
        testManualExampleRecord();
        testMultipleRecords();
        testRoundTrip();
        testEmptyProgram();
        testWriterRejectsOversizedBase();
        testWriterRejectsOverflowPastEndOfAddressSpace();
        testReaderRejectsBadLeadingColon();
        testReaderRejectsBadChecksum();
        testReaderRejectsTruncatedRecord();
        testReaderRejectsMissingEof();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
