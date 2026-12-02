#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=gbrom` (link-output only, same group as Raw/ColecoRom/Sms - see FileFormat.h): the
// bytes `--target=sm83-gameboy --format=raw` writes, padded with 0xFF up to the fixed 32768-byte
// "ROM ONLY" cartridge size and stamped with the real Game Boy cartridge header (Pan Docs, "The
// Cartridge Header") at $0100-$014F:
//   $0100-$0103  entry point - left exactly as the linked program's own `nop`/`jp start`
//   $0104-$0133  the Nintendo logo bitmap (kGameboyLogo, SM83GameboyEntry.h) - the console's boot
//                ROM refuses to run a cartridge whose copy doesn't match this exact public
//                constant byte-for-byte
//   $0134-$0143  title: a fixed constant (kGameboyTitle below), space-padded to 16 bytes - this
//                project has no per-program title to draw from any more than ColecoRomFormat's
//                cartridge header does
//   $0144-$0145  new licensee code: $00 $00 (none)
//   $0146        SGB flag: $00 (no Super Game Boy support)
//   $0147        cartridge type: $00 (ROM ONLY - no memory bank controller; this writer never
//                produces a banked cartridge, see docs/known-bugs.md)
//   $0148        ROM size: $00 (32 KiB, 2 banks, no banking)
//   $0149        RAM size: $00 (none)
//   $014A        destination code: $01 (non-Japanese)
//   $014B        old licensee code: $00 (none)
//   $014C        mask ROM version: $00
//   $014D        header checksum: the documented algorithm, over $0134-$014C
//   $014E-$014F  global checksum, big-endian: the plain sum of every other byte in the ROM
// Reading validates the logo, both checksums, and the fixed 32768-byte size.
class GameboyRomFormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

class GameboyRomFormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
