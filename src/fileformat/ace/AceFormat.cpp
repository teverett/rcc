#include "AceFormat.h"

#include <stdexcept>

namespace rcc {

namespace {

constexpr size_t kHeaderFieldsSize = 25;
constexpr uint8_t kFileTypeBytes = 0xFF;

void appendU16LE(std::string &out, uint16_t v) {
    out.push_back(static_cast<char>(v & 0xFF));
    out.push_back(static_cast<char>((v >> 8) & 0xFF));
}

uint16_t readU16LE(const std::string &bytes, size_t pos) {
    return static_cast<uint16_t>(static_cast<uint8_t>(bytes[pos]) |
                                  (static_cast<uint16_t>(static_cast<uint8_t>(bytes[pos + 1])) << 8));
}

uint8_t xorChecksum(const std::string &bytes, size_t pos, size_t len) {
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) sum ^= static_cast<uint8_t>(bytes[pos + i]);
    return sum;
}

}  // namespace

std::string AceFormatWriter::write(const ObjectFile &obj) const {
    if (obj.base > 0xFFFF || obj.base + obj.textBytes.size() > 0x10000) {
        throw std::runtime_error("AceFormat: program (base=" + std::to_string(obj.base) + ", " +
                                  std::to_string(obj.textBytes.size()) +
                                  " bytes) doesn't fit in the Z80's 16-bit address space");
    }
    if (obj.textBytes.size() > 0xFFFF) {
        throw std::runtime_error("AceFormat: program is too large for the header's 16-bit file-length field");
    }

    std::string out;

    // Header chunk: a 2-byte length prefix (26: the 25-byte header plus its own checksum byte),
    // then the header block itself.
    std::string header;
    header.reserve(kHeaderFieldsSize);
    header.push_back(static_cast<char>(kFileTypeBytes));
    const char *name = "RCC";
    size_t nameLen = 3;
    for (size_t i = 0; i < 10; i++) header.push_back(i < nameLen ? name[i] : ' ');
    appendU16LE(header, static_cast<uint16_t>(obj.textBytes.size()));
    appendU16LE(header, static_cast<uint16_t>(obj.base));
    for (size_t i = 0; i < 5; i++) {
        header.push_back(' ');
        header.push_back(' ');
    }
    appendU16LE(out, static_cast<uint16_t>(header.size() + 1));
    out += header;
    out.push_back(static_cast<char>(xorChecksum(header, 0, header.size())));

    // Data chunk: a 2-byte length prefix (the program's own byte count plus its own checksum
    // byte), then the program's own bytes, then their checksum.
    std::string data(reinterpret_cast<const char *>(obj.textBytes.data()), obj.textBytes.size());
    appendU16LE(out, static_cast<uint16_t>(data.size() + 1));
    out += data;
    out.push_back(static_cast<char>(xorChecksum(data, 0, data.size())));

    return out;
}

ObjectFile AceFormatReader::read(const std::string &bytes) const {
    if (bytes.size() < 2) throw std::runtime_error("AceFormat: file too short for a header chunk's length prefix");
    uint16_t headerChunkLen = readU16LE(bytes, 0);
    if (headerChunkLen != kHeaderFieldsSize + 1) {
        throw std::runtime_error("AceFormat: header chunk length must be " +
                                  std::to_string(kHeaderFieldsSize + 1) + ", got " + std::to_string(headerChunkLen));
    }
    if (bytes.size() < 2 + static_cast<size_t>(headerChunkLen)) {
        throw std::runtime_error("AceFormat: file truncated inside the header chunk");
    }
    size_t headerPos = 2;
    uint8_t headerChecksum = xorChecksum(bytes, headerPos, kHeaderFieldsSize);
    uint8_t storedHeaderChecksum = static_cast<uint8_t>(bytes[headerPos + kHeaderFieldsSize]);
    if (headerChecksum != storedHeaderChecksum) {
        throw std::runtime_error("AceFormat: header checksum mismatch");
    }

    uint16_t fileLength = readU16LE(bytes, headerPos + 11);
    uint16_t startAddress = readU16LE(bytes, headerPos + 13);

    size_t dataChunkStart = 2 + headerChunkLen;
    if (bytes.size() < dataChunkStart + 2) {
        throw std::runtime_error("AceFormat: file too short for a data chunk's length prefix");
    }
    uint16_t dataChunkLen = readU16LE(bytes, dataChunkStart);
    if (dataChunkLen != static_cast<uint16_t>(fileLength + 1)) {
        throw std::runtime_error("AceFormat: data chunk length doesn't match the header's own file-length field");
    }
    if (bytes.size() < dataChunkStart + 2 + static_cast<size_t>(dataChunkLen)) {
        throw std::runtime_error("AceFormat: file truncated inside the data chunk");
    }
    size_t dataPos = dataChunkStart + 2;
    uint8_t dataChecksum = xorChecksum(bytes, dataPos, fileLength);
    uint8_t storedDataChecksum = static_cast<uint8_t>(bytes[dataPos + fileLength]);
    if (dataChecksum != storedDataChecksum) {
        throw std::runtime_error("AceFormat: data checksum mismatch");
    }

    ObjectFile obj;
    obj.base = startAddress;
    obj.textBytes.assign(bytes.begin() + static_cast<long>(dataPos),
                          bytes.begin() + static_cast<long>(dataPos) + fileLength);
    return obj;
}

}  // namespace rcc
