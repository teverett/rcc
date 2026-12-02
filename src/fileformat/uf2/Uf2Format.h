#pragma once

#include <cstdint>

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=uf2` (link-output only, same group as Raw/Decb/Cmd/ColecoRom - see FileFormat.h):
// the Microsoft/Raspberry Pi "USB Flashing Format" (github.com/microsoft/uf2), the format every
// RP2040/RP2350 board's BOOTSEL mass-storage drive accepts by simply copying the file onto it.
// A sequence of fixed-size 512-byte blocks, each:
//   u32 magicStart0 (0x0A324655), u32 magicStart1 (0x9E5D5157),
//   u32 flags, u32 targetAddr, u32 payloadSize, u32 blockNo, u32 numBlocks,
//   u32 fileSize_or_familyID, u8 data[476], u32 magicEnd (0x0AB16F30)
// all little-endian. This writer always sets the "family ID present" flag (0x00002000) and fills
// the last word of the header with `kRp2350FamilyId`, and always uses a 256-byte payload (the
// convention every real UF2 producer/consumer uses, leaving `data`'s last 220 bytes zero), so one
// block holds up to 256 bytes of `.text` at `obj.base + <running offset>`. The reader accepts any
// payloadSize up to 476 and any block order, round-tripping a file this writer produced and also
// rejecting structurally invalid input (bad magic, truncated blocks, a payload bigger than the
// data array, inconsistent numBlocks/blockNo, a missing family ID).
// Like DecbFormat/CmdFormat, this is the on-disk file's own bytes, not a filesystem - the
// BOOTSEL drive's FAT view of it is the real device's own firmware, outside rcc's scope.
class Uf2FormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

class Uf2FormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

// RP2350 running in Arm Secure state (no TrustZone partition table) - the family ID picotool and
// the Pico SDK use for a plain, unpartitioned RP2350 image. RP2350's other two IDs
// (0xe48bff5a RISC-V/Hazard3, 0xe48bff5b Arm Non-Secure) are for cores/states this backend
// doesn't target - see ArmMCodegen.h's own comment on the Security Extension being out of scope.
constexpr uint32_t kRp2350FamilyId = 0xe48bff59u;

}  // namespace rcc
