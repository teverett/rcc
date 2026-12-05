#include "AmigaHunkFormat.h"

#include <cstdint>
#include <stdexcept>

namespace rcc {

namespace {
constexpr uint32_t kHunkHeader = 0x000003F3;
constexpr uint32_t kHunkCode = 0x000003E9;
constexpr uint32_t kHunkReloc32 = 0x000003EC;
constexpr uint32_t kHunkEnd = 0x000003F2;

void putBE32(std::string &out, uint32_t v) {
    out.push_back(static_cast<char>((v >> 24) & 0xFF));
    out.push_back(static_cast<char>((v >> 16) & 0xFF));
    out.push_back(static_cast<char>((v >> 8) & 0xFF));
    out.push_back(static_cast<char>(v & 0xFF));
}

uint32_t getBE32(const std::string &bytes, size_t offset) {
    if (offset + 4 > bytes.size()) throw std::runtime_error("AmigaHunkFormat: truncated file");
    return (static_cast<uint8_t>(bytes[offset]) << 24) | (static_cast<uint8_t>(bytes[offset + 1]) << 16) |
           (static_cast<uint8_t>(bytes[offset + 2]) << 8) | static_cast<uint8_t>(bytes[offset + 3]);
}
}  // namespace

std::string AmigaHunkFormatWriter::write(const ObjectFile &obj) const {
    std::string code(reinterpret_cast<const char *>(obj.textBytes.data()), obj.textBytes.size());
    // Every hunk's byte length must be a whole number of longwords - HUNK_CODE/HUNK_HEADER's own
    // size fields count longwords, not bytes (68000 word alignment already keeps this a no-op in
    // practice, but a trailing `db` array can still leave an odd tail - see M68kCodegen.cpp).
    while (code.size() % 4 != 0) code.push_back('\0');
    uint32_t sizeLongs = static_cast<uint32_t>(code.size() / 4);

    std::string out;
    putBE32(out, kHunkHeader);
    putBE32(out, 0);           // no resident-library name list
    putBE32(out, 1);           // table_size: one hunk
    putBE32(out, 0);           // first_hunk
    putBE32(out, 0);           // last_hunk
    putBE32(out, sizeLongs);   // this hunk's size, in longwords (no CHIP/FAST memory flag bits)

    putBE32(out, kHunkCode);
    putBE32(out, sizeLongs);
    out += code;

    if (!obj.relocatedOffsets.empty()) {
        putBE32(out, kHunkReloc32);
        putBE32(out, static_cast<uint32_t>(obj.relocatedOffsets.size()));
        putBE32(out, 0);  // every reference in this single-hunk program targets hunk 0
        for (uint32_t offset : obj.relocatedOffsets) putBE32(out, offset);
        putBE32(out, 0);  // terminates the (count, hunk, offsets...) run list
    }

    putBE32(out, kHunkEnd);
    return out;
}

ObjectFile AmigaHunkFormatReader::read(const std::string &bytes) const {
    size_t pos = 0;
    if (getBE32(bytes, pos) != kHunkHeader) throw std::runtime_error("AmigaHunkFormat: missing HUNK_HEADER magic");
    pos += 4;
    // Resident-library name list: a sequence of (longword count, that many longwords of name),
    // terminated by a zero count. rcc never emits one, but a conforming reader still has to skip
    // whatever a real Amiga linker's output might carry here.
    while (true) {
        uint32_t nameLongs = getBE32(bytes, pos);
        pos += 4;
        if (nameLongs == 0) break;
        pos += static_cast<size_t>(nameLongs) * 4;
    }
    uint32_t tableSize = getBE32(bytes, pos);
    pos += 4;
    uint32_t firstHunk = getBE32(bytes, pos);
    pos += 4;
    uint32_t lastHunk = getBE32(bytes, pos);
    pos += 4;
    if (tableSize != 1 || firstHunk != 0 || lastHunk != 0) {
        throw std::runtime_error("AmigaHunkFormat: only a single-hunk executable is supported");
    }
    uint32_t sizeLongs = getBE32(bytes, pos) & 0x3FFFFFFF;  // low 30 bits; top 2 are memory-type flags
    pos += 4;

    if (getBE32(bytes, pos) != kHunkCode) throw std::runtime_error("AmigaHunkFormat: expected HUNK_CODE");
    pos += 4;
    uint32_t codeLongs = getBE32(bytes, pos);
    pos += 4;
    if (codeLongs != sizeLongs) {
        throw std::runtime_error("AmigaHunkFormat: HUNK_CODE size doesn't match the header's own hunk size");
    }
    size_t codeBytes = static_cast<size_t>(codeLongs) * 4;
    if (pos + codeBytes > bytes.size()) throw std::runtime_error("AmigaHunkFormat: truncated HUNK_CODE body");

    ObjectFile obj;
    obj.textBytes.assign(bytes.begin() + static_cast<long>(pos), bytes.begin() + static_cast<long>(pos + codeBytes));
    pos += codeBytes;

    uint32_t next = getBE32(bytes, pos);
    if (next == kHunkReloc32) {
        pos += 4;
        while (true) {
            uint32_t count = getBE32(bytes, pos);
            pos += 4;
            if (count == 0) break;
            uint32_t hunkNum = getBE32(bytes, pos);
            pos += 4;
            if (hunkNum != 0) throw std::runtime_error("AmigaHunkFormat: relocation references a hunk other than 0");
            for (uint32_t i = 0; i < count; i++) {
                obj.relocatedOffsets.push_back(getBE32(bytes, pos));
                pos += 4;
            }
        }
        next = getBE32(bytes, pos);
    }
    if (next != kHunkEnd) throw std::runtime_error("AmigaHunkFormat: expected HUNK_END");

    obj.base = 0;
    obj.unitBits = 8;
    return obj;
}

}  // namespace rcc
