#include "Esp8266ImageFormat.h"

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace rcc {

namespace {
constexpr uint8_t kMagic = 0xE9;
// QIO flash mode, 4 Mbit size, 40 MHz frequency - the most common real ESP8266 module defaults;
// unverified against real hardware (see docs/known-bugs.md).
constexpr uint8_t kFlashMode = 0x00;
constexpr uint8_t kFlashSizeFreq = 0x00;
constexpr uint8_t kChecksumSeed = 0xEF;

void put32LE(std::string &out, uint32_t v) {
    out.push_back(static_cast<char>(v & 0xFF));
    out.push_back(static_cast<char>((v >> 8) & 0xFF));
    out.push_back(static_cast<char>((v >> 16) & 0xFF));
    out.push_back(static_cast<char>((v >> 24) & 0xFF));
}
uint32_t get32LE(const std::string &bytes, size_t off) {
    return static_cast<uint8_t>(bytes[off]) | (static_cast<uint32_t>(static_cast<uint8_t>(bytes[off + 1])) << 8) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[off + 2])) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(bytes[off + 3])) << 24);
}

struct Segment {
    uint32_t loadAddr;
    std::string data;
};
}  // namespace

std::string Esp8266ImageFormatWriter::write(const ObjectFile &obj) const {
    std::string out;
    out.push_back(static_cast<char>(kMagic));
    out.push_back(static_cast<char>(1));  // one segment
    out.push_back(static_cast<char>(kFlashMode));
    out.push_back(static_cast<char>(kFlashSizeFreq));
    put32LE(out, obj.base);  // entry point: the start of the one code segment

    put32LE(out, obj.base);
    put32LE(out, static_cast<uint32_t>(obj.textBytes.size()));
    out.append(reinterpret_cast<const char *>(obj.textBytes.data()), obj.textBytes.size());

    uint8_t checksum = kChecksumSeed;
    for (uint8_t b : obj.textBytes) checksum ^= b;

    // Zero padding so the checksum byte lands at the last byte of a 16-byte block (i.e. so the
    // file's total length, including that byte, is a multiple of 16).
    while ((out.size() % 16) != 15) out.push_back('\0');
    out.push_back(static_cast<char>(checksum));
    return out;
}

ObjectFile Esp8266ImageFormatReader::read(const std::string &bytes) const {
    if (bytes.size() < 8) throw std::runtime_error("Esp8266ImageFormat: file is shorter than the 8-byte header");
    if (static_cast<uint8_t>(bytes[0]) != kMagic) {
        throw std::runtime_error("Esp8266ImageFormat: bad magic byte (expected 0xE9)");
    }
    uint8_t segCount = static_cast<uint8_t>(bytes[1]);
    uint32_t entry = get32LE(bytes, 4);

    std::vector<Segment> segments;
    size_t pos = 8;
    uint8_t checksum = kChecksumSeed;
    for (uint8_t i = 0; i < segCount; i++) {
        if (pos + 8 > bytes.size()) throw std::runtime_error("Esp8266ImageFormat: truncated segment header");
        uint32_t loadAddr = get32LE(bytes, pos);
        uint32_t len = get32LE(bytes, pos + 4);
        pos += 8;
        if (pos + len > bytes.size()) throw std::runtime_error("Esp8266ImageFormat: truncated segment data");
        std::string data = bytes.substr(pos, len);
        for (char c : data) checksum ^= static_cast<uint8_t>(c);
        segments.push_back({loadAddr, std::move(data)});
        pos += len;
    }

    // Padding runs up to (but not including) the byte that makes the total length one short of
    // a multiple of 16; that next byte is the checksum.
    while ((pos % 16) != 15) {
        if (pos >= bytes.size()) throw std::runtime_error("Esp8266ImageFormat: truncated before checksum byte");
        pos++;
    }
    if (pos >= bytes.size()) throw std::runtime_error("Esp8266ImageFormat: missing checksum byte");
    uint8_t storedChecksum = static_cast<uint8_t>(bytes[pos]);
    if (storedChecksum != checksum) throw std::runtime_error("Esp8266ImageFormat: checksum mismatch");

    if (segments.size() != 1) {
        throw std::runtime_error("Esp8266ImageFormat: " + std::to_string(segments.size()) +
                                  " segments read and checksum-verified, but only a single-segment image "
                                  "converts to an ObjectFile");
    }
    ObjectFile obj;
    obj.base = segments[0].loadAddr;
    obj.textBytes.assign(segments[0].data.begin(), segments[0].data.end());
    (void)entry;  // equals obj.base for every image this writer produces; not re-checked here
    return obj;
}

}  // namespace rcc
