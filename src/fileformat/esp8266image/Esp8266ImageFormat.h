#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=esp8266img` (link-output only, same group as Raw/ColecoRom - see FileFormat.h):
// esptool.py's own ESP8266 firmware image layout, the format the ROM bootloader itself reads off
// SPI flash to copy each segment into RAM and jump to the entry point - a legitimate native
// executable container, not a disk/boot image.
//
// Header (8 bytes): magic 0xE9, segment count, SPI flash mode, a packed flash-size/frequency
// byte, then a 4-byte little-endian entry-point address. Each segment follows as a 4-byte
// little-endian load address, a 4-byte little-endian length, then that many data bytes. After
// every segment, zero padding bytes bring the file to one byte short of a 16-byte boundary, then
// one checksum byte: 0xEF XORed with every segment data byte (header and segment headers
// excluded).
//
// Esp8266ImageFormatWriter always writes exactly one segment (`obj.base`/`obj.textBytes`): the
// linked program's own IRAM code image (see Esp8266LinkerFactory.h) - DRAM globals carry no
// initializer bytes of their own in this image, so there's nothing for a second segment to hold
// (see Esp8266Codegen.h's own header comment on why). The flash mode/size/frequency byte is a
// fixed, conservative default (QIO, 4 Mbit, 40 MHz) rather than board-probed - see
// docs/known-bugs.md for why this can't be verified further. Esp8266ImageFormatReader accepts
// any number of segments and verifies every one's checksum contribution, but only a single-
// segment image converts to an ObjectFile.
class Esp8266ImageFormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

class Esp8266ImageFormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
