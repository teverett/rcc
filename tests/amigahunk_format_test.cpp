#include "fileformat/amigahunk/AmigaHunkFormat.h"

#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

void pushBE32(std::string &out, uint32_t v) {
    out.push_back(static_cast<char>((v >> 24) & 0xFF));
    out.push_back(static_cast<char>((v >> 16) & 0xFF));
    out.push_back(static_cast<char>((v >> 8) & 0xFF));
    out.push_back(static_cast<char>(v & 0xFF));
}

// `expected += "\x00..."` would truncate at the embedded NUL (operator+=(const char*) treats it
// as a C string); this appends each byte individually instead.
void appendBytes(std::string &out, std::initializer_list<unsigned char> bytes) {
    for (unsigned char b : bytes) out.push_back(static_cast<char>(b));
}

// No relocations: HUNK_HEADER/HUNK_CODE/HUNK_END only, exactly byte for byte.
void testNoRelocationsExactBytes() {
    rcc::ObjectFile obj;
    obj.textBytes = {0x4E, 0x71, 0x4E, 0x75};  // nop; rts - already a multiple of 4 bytes

    rcc::AmigaHunkFormatWriter writer;
    std::string bytes = writer.write(obj);

    std::string expected;
    pushBE32(expected, 0x000003F3);  // HUNK_HEADER
    pushBE32(expected, 0);           // no resident libraries
    pushBE32(expected, 1);           // table_size
    pushBE32(expected, 0);           // first_hunk
    pushBE32(expected, 0);           // last_hunk
    pushBE32(expected, 1);           // hunk size: 1 longword
    pushBE32(expected, 0x000003E9);  // HUNK_CODE
    pushBE32(expected, 1);           // size: 1 longword
    appendBytes(expected, {0x4E, 0x71, 0x4E, 0x75});
    pushBE32(expected, 0x000003F2);  // HUNK_END
    require(bytes == expected, "no-relocation layout doesn't match HUNK_HEADER/HUNK_CODE/HUNK_END exactly");
}

// An odd-length (non-multiple-of-4) body is zero-padded up to the next longword boundary.
void testPadsToLongwordBoundary() {
    rcc::ObjectFile obj;
    obj.textBytes = {0x01, 0x02, 0x03};  // 3 bytes - not a whole number of longwords

    rcc::AmigaHunkFormatWriter writer;
    std::string bytes = writer.write(obj);

    std::string expected;
    pushBE32(expected, 0x000003F3);
    pushBE32(expected, 0);
    pushBE32(expected, 1);
    pushBE32(expected, 0);
    pushBE32(expected, 0);
    pushBE32(expected, 1);
    pushBE32(expected, 0x000003E9);
    pushBE32(expected, 1);
    appendBytes(expected, {0x01, 0x02, 0x03, 0x00});
    pushBE32(expected, 0x000003F2);
    require(bytes == expected, "odd-length body wasn't zero-padded to a 4-byte boundary");
}

// relocatedOffsets produces a (count, hunk=0, offsets...) HUNK_RELOC32 block, byte for byte.
void testRelocationsExactBytes() {
    rcc::ObjectFile obj;
    obj.textBytes = {0x4E, 0xB9, 0x00, 0x00, 0x00, 0x08, 0x4E, 0x75};  // jsr $8; rts
    obj.relocatedOffsets = {2};  // the jsr's own 4-byte absolute operand field

    rcc::AmigaHunkFormatWriter writer;
    std::string bytes = writer.write(obj);

    std::string expected;
    pushBE32(expected, 0x000003F3);
    pushBE32(expected, 0);
    pushBE32(expected, 1);
    pushBE32(expected, 0);
    pushBE32(expected, 0);
    pushBE32(expected, 2);  // 8 bytes = 2 longwords
    pushBE32(expected, 0x000003E9);
    pushBE32(expected, 2);
    appendBytes(expected, {0x4E, 0xB9, 0x00, 0x00, 0x00, 0x08, 0x4E, 0x75});
    pushBE32(expected, 0x000003EC);  // HUNK_RELOC32
    pushBE32(expected, 1);           // one offset
    pushBE32(expected, 0);           // targeting hunk 0
    pushBE32(expected, 2);           // at byte offset 2
    pushBE32(expected, 0);           // terminator
    pushBE32(expected, 0x000003F2);
    require(bytes == expected, "relocation layout doesn't match the expected HUNK_RELOC32 block");
}

// Writer -> reader reproduces textBytes and relocatedOffsets, with and without relocations.
void testRoundTrip() {
    {
        rcc::ObjectFile obj;
        obj.textBytes = {0x4E, 0x71, 0x4E, 0x75, 0x60, 0xFE};  // nop; rts; bra *
        rcc::AmigaHunkFormatWriter writer;
        rcc::AmigaHunkFormatReader reader;
        rcc::ObjectFile back = reader.read(writer.write(obj));
        std::vector<uint8_t> padded = obj.textBytes;
        padded.push_back(0);
        padded.push_back(0);
        require(back.textBytes == padded, "no-reloc round trip lost or mis-padded the program bytes");
        require(back.relocatedOffsets.empty(), "no-reloc round trip invented a relocation");
    }
    {
        rcc::ObjectFile obj;
        obj.textBytes = {0x4E, 0xB9, 0x00, 0x00, 0x00, 0x08, 0x4E, 0x75, 0x4E, 0x71, 0x4E, 0x75};
        obj.relocatedOffsets = {2, 8};
        rcc::AmigaHunkFormatWriter writer;
        rcc::AmigaHunkFormatReader reader;
        rcc::ObjectFile back = reader.read(writer.write(obj));
        require(back.textBytes == obj.textBytes, "multi-reloc round trip lost the program bytes");
        require(back.relocatedOffsets == obj.relocatedOffsets, "multi-reloc round trip lost the relocation offsets");
    }
}

void rejects(const std::string &bytes, const char *why) {
    rcc::AmigaHunkFormatReader reader;
    try {
        reader.read(bytes);
    } catch (const std::runtime_error &) {
        return;
    }
    throw std::runtime_error(std::string("should have rejected: ") + why);
}

void testMalformedInput() {
    rejects("", "empty file");
    std::string wrongMagic;
    pushBE32(wrongMagic, 0);
    rejects(wrongMagic, "wrong HUNK_HEADER magic");

    // Truncated right after a valid-looking header.
    std::string truncated;
    pushBE32(truncated, 0x000003F3);
    pushBE32(truncated, 0);
    pushBE32(truncated, 1);
    rejects(truncated, "truncated header");

    // A two-hunk table (unsupported: this writer/reader only knows single-hunk executables).
    std::string twoHunks;
    pushBE32(twoHunks, 0x000003F3);
    pushBE32(twoHunks, 0);
    pushBE32(twoHunks, 2);
    pushBE32(twoHunks, 0);
    pushBE32(twoHunks, 1);
    pushBE32(twoHunks, 1);
    pushBE32(twoHunks, 1);
    rejects(twoHunks, "more than one hunk");

    // HUNK_CODE's own size disagreeing with the header's declared hunk size.
    std::string mismatch;
    pushBE32(mismatch, 0x000003F3);
    pushBE32(mismatch, 0);
    pushBE32(mismatch, 1);
    pushBE32(mismatch, 0);
    pushBE32(mismatch, 0);
    pushBE32(mismatch, 2);
    pushBE32(mismatch, 0x000003E9);
    pushBE32(mismatch, 1);
    appendBytes(mismatch, {0x00, 0x00, 0x00, 0x00});
    rejects(mismatch, "HUNK_CODE size disagreeing with the header");

    // Missing HUNK_END.
    std::string noEnd;
    pushBE32(noEnd, 0x000003F3);
    pushBE32(noEnd, 0);
    pushBE32(noEnd, 1);
    pushBE32(noEnd, 0);
    pushBE32(noEnd, 0);
    pushBE32(noEnd, 1);
    pushBE32(noEnd, 0x000003E9);
    pushBE32(noEnd, 1);
    appendBytes(noEnd, {0x00, 0x00, 0x00, 0x00});
    rejects(noEnd, "missing HUNK_END");

    // A relocation naming a hunk other than 0 (this single-hunk writer/reader never produces one).
    std::string badHunk;
    pushBE32(badHunk, 0x000003F3);
    pushBE32(badHunk, 0);
    pushBE32(badHunk, 1);
    pushBE32(badHunk, 0);
    pushBE32(badHunk, 0);
    pushBE32(badHunk, 1);
    pushBE32(badHunk, 0x000003E9);
    pushBE32(badHunk, 1);
    appendBytes(badHunk, {0x00, 0x00, 0x00, 0x00});
    pushBE32(badHunk, 0x000003EC);
    pushBE32(badHunk, 1);
    pushBE32(badHunk, 1);  // hunk 1, not 0
    pushBE32(badHunk, 0);
    pushBE32(badHunk, 0);
    pushBE32(badHunk, 0x000003F2);
    rejects(badHunk, "relocation targeting a hunk other than 0");
}

}  // namespace

int main() {
    try {
        testNoRelocationsExactBytes();
        testPadsToLongwordBoundary();
        testRelocationsExactBytes();
        testRoundTrip();
        testMalformedInput();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
