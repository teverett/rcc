#include "IntelHexFormat.h"

#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace rcc {

namespace {

constexpr size_t kBytesPerRecord = 16;

uint8_t checksumOf(uint8_t count, uint16_t addr, uint8_t type, const uint8_t *data, size_t dataLen) {
    uint8_t sum = count + static_cast<uint8_t>(addr >> 8) + static_cast<uint8_t>(addr & 0xFF) + type;
    for (size_t i = 0; i < dataLen; i++) sum += data[i];
    return static_cast<uint8_t>((~sum) + 1);
}

void writeRecord(std::ostringstream &out, uint16_t addr, uint8_t type, const uint8_t *data, size_t dataLen) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), ":%02X%04X%02X", static_cast<unsigned>(dataLen), addr, type);
    out << buf;
    for (size_t i = 0; i < dataLen; i++) {
        std::snprintf(buf, sizeof(buf), "%02X", data[i]);
        out << buf;
    }
    std::snprintf(buf, sizeof(buf), "%02X", checksumOf(static_cast<uint8_t>(dataLen), addr, type, data, dataLen));
    out << buf << "\n";
}

int hexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

uint8_t readByte(const std::string &line, size_t pos) {
    if (pos + 2 > line.size()) throw std::runtime_error("IntelHexFormat: record truncated mid-byte");
    int hi = hexDigit(line[pos]);
    int lo = hexDigit(line[pos + 1]);
    if (hi < 0 || lo < 0) throw std::runtime_error("IntelHexFormat: non-hex digit in record");
    return static_cast<uint8_t>((hi << 4) | lo);
}

}  // namespace

std::string IntelHexFormatWriter::write(const ObjectFile &obj) const {
    if (obj.base > 0xFFFF) {
        throw std::runtime_error("IntelHexFormat: load address " + std::to_string(obj.base) +
                                  " doesn't fit in Intel HEX's 16-bit address field");
    }
    if (obj.base + obj.textBytes.size() > 0x10000) {
        throw std::runtime_error("IntelHexFormat: program runs past address 0xFFFF");
    }
    std::ostringstream out;
    for (size_t i = 0; i < obj.textBytes.size(); i += kBytesPerRecord) {
        size_t len = std::min(kBytesPerRecord, obj.textBytes.size() - i);
        writeRecord(out, static_cast<uint16_t>(obj.base + i), 0x00, obj.textBytes.data() + i, len);
    }
    writeRecord(out, 0, 0x01, nullptr, 0);
    return out.str();
}

ObjectFile IntelHexFormatReader::read(const std::string &bytes) const {
    ObjectFile obj;
    bool haveBase = false;
    bool sawEof = false;
    size_t pos = 0;
    while (pos < bytes.size()) {
        size_t lineEnd = bytes.find('\n', pos);
        std::string line = bytes.substr(pos, lineEnd == std::string::npos ? std::string::npos : lineEnd - pos);
        pos = lineEnd == std::string::npos ? bytes.size() : lineEnd + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty()) continue;
        if (line[0] != ':') throw std::runtime_error("IntelHexFormat: record doesn't start with ':'");
        if (line.size() < 11) throw std::runtime_error("IntelHexFormat: record shorter than the minimum header");

        uint8_t count = readByte(line, 1);
        uint16_t addr = (static_cast<uint16_t>(readByte(line, 3)) << 8) | readByte(line, 5);
        uint8_t type = readByte(line, 7);
        size_t dataStart = 9;
        if (line.size() < dataStart + static_cast<size_t>(count) * 2 + 2) {
            throw std::runtime_error("IntelHexFormat: record shorter than its own declared byte count");
        }
        std::vector<uint8_t> data(count);
        for (size_t i = 0; i < count; i++) data[i] = readByte(line, dataStart + i * 2);
        uint8_t checksum = readByte(line, dataStart + static_cast<size_t>(count) * 2);
        uint8_t expected = checksumOf(count, addr, type, data.data(), data.size());
        if (checksum != expected) throw std::runtime_error("IntelHexFormat: checksum mismatch in record");

        if (type == 0x01) {
            sawEof = true;
            break;
        }
        if (type != 0x00) throw std::runtime_error("IntelHexFormat: unsupported record type " + std::to_string(type));

        if (!haveBase) {
            obj.base = addr;
            haveBase = true;
        }
        size_t offset = static_cast<size_t>(addr) - obj.base;
        if (obj.textBytes.size() < offset + count) obj.textBytes.resize(offset + count);
        for (size_t i = 0; i < count; i++) obj.textBytes[offset + i] = data[i];
    }
    if (!sawEof) throw std::runtime_error("IntelHexFormat: input has no EOF (type 01) record");
    return obj;
}

}  // namespace rcc
