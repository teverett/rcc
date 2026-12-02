#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=snesrom` (link-output only, same group as Raw/NesRom/ColecoRom - see FileFormat.h):
// a minimal LoROM Super Nintendo/Super Famicom cartridge image - the memory map every SNES
// emulator and flash cart reads, documented in the long-public, widely mirrored SNES ROM header
// reference (e.g. the "SNES ROM header" FAQ and every SNES development wiki's "Memory Map"
// page). Exactly one 32KB bank, mapped straight onto the CPU's own $8000-$FFFF (LoROM bank $00),
// matching how NesRomFormat's own NROM support is the simplest legal configuration for that
// console: no bankswitching, no second/larger ROM size, no battery-backed SRAM - the scope this
// backend's codegen itself keeps to (see W65816Codegen.h's "SINGLE BANK ONLY").
//
// Layout (`obj.textBytes`, up to 32704 bytes, padded with `$FF` - the same "maximally
// predictable on a misread" convention NesRomFormat/Atari2600RomFormat use):
//   file offset $0000-$7FBF (32704 bytes): obj.textBytes, loaded at obj.base ($8000)
//   file offset $7FC0-$7FDF (32 bytes):    the LoROM header (see below)
//   file offset $7FE0-$7FE3 (4 bytes):     reserved, zero
//   file offset $7FE4-$7FEF (12 bytes):    native-mode COP/BRK/ABORT/NMI/(unused)/IRQ vectors
//   file offset $7FF0-$7FF3 (4 bytes):     reserved, zero
//   file offset $7FF4-$7FFF (12 bytes):    emulation-mode COP/(unused)/ABORT/NMI/RESET/IRQ-BRK
//
// The header (21-byte title, map mode, cartridge type, ROM size, RAM size, country, licensee,
// version, then the checksum complement and checksum, each 16-bit little-endian) sits near the
// end of the bank, at CPU address $FFC0 - the documented LoROM convention; map mode $20 is
// "LoROM, slow ROM" and cartridge type $00 is "ROM only, no extra chips", the simplest legal
// values. ROM size and RAM size are each encoded as log2(size in KB) (so 32KB's own ROM-size
// byte is 5); RAM size 0 means no cartridge SRAM, which this format never provides. Country $01
// and licensee $00 are this format's own fixed homebrew defaults (no real licensee was assigned);
// version is always 0. The checksum is the 16-bit sum, with wraparound, of every byte in the
// 32768-byte image with the checksum and its complement themselves treated as $00 while summing;
// the complement is the checksum XOR $FFFF - the documented SNES algorithm, and the only
// practical way most tools and emulators validate a LoROM header at all (there is no fixed magic
// signature the way `NES\x1A` is for iNES - checksum + complement summing to $FFFF is the
// accepted heuristic).
//
// Every vector here (both native and emulation) points at `obj.base`, including NMI and IRQ:
// src/rt/snes/snes.c never sets $4200's NMI-enable bit or clears I, so neither is ever taken in
// practice (see that runtime's own header comment on why it polls $4212 for vblank instead of
// using an interrupt) - this mirrors NesRomFormat's identical "every vector points at the one
// entry point" convention, for the same reason: there is no second, independently-addressable
// handler this format's writer is told about.
class SnesRomFormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

// Validates the checksum/complement pair (the one real structural check a LoROM header
// supports - see this header's own comment) and the file's fixed 32768-byte size, then recovers
// `obj.base` from the emulation-mode RESET vector and `obj.textBytes` from the leading, non-
// header portion of the bank.
class SnesRomFormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
