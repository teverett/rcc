#include "Apple2BootSector.h"

#include <sstream>
#include <stdexcept>

#include "codegen/m6502/M6502Assembler.h"

namespace rcc {

namespace {
constexpr uint32_t kMinSectors = 1;
constexpr uint32_t kMaxSectors = 15;  // track 0 physical sectors 1..15 (v1 scope - see header)
}  // namespace

// ---------------------------------------------------------------------------------------------
// Byte 0 of this sector is NOT part of the executable code below - it's consumed by the real
// Autostart ROM's own disk-boot routine ($C600-$C6FF, chip 341-0027-a) before this code ever
// runs. Disassembled directly off the real ROM bytes (py65, cross-checked against Worth &
// Lechner's "Beneath Apple DOS" and Sather's "Understanding the Apple II"): that ROM reads track
// 0/sector 0 to $0800 itself, then - the key fact this whole file now rests on - keeps reading
// *sequential sector numbers* (1, 2, 3, ...) into $0900, $0A00, $0B00, ... using its own GCR
// decode, comparing each sector's own address-field sector number against the next one it wants
// (`CMP $3D` in the real ROM) and simply retrying (across as many disk revolutions as it takes)
// on a mismatch - never accepting an out-of-order or already-seen sector. It keeps doing this
// until its own count of sectors read matches *the byte sitting at $0800*, then jumps to $0801 -
// not $0800. A boot sector whose first real instruction (here, `sei`, opcode 0x78 = 120) sits at
// offset 0 gets read by the ROM as "load 120 sectors", which don't exist on a 16-sector track,
// hanging the real ROM forever before this code ever runs - confirmed by tracing CPU PC in MAME,
// which never once reached $0800+. Byte 0 is therefore reserved for that count
// (sectorCount + 1, the +1 counting this sector itself), and the real code below is assembled to
// run from $0801, one byte short of the sector's own 256-byte budget - see
// buildApple2BootSector()'s own prepended-byte logic at the bottom of this file.
//
// This boot sector's own code, then, never touches the Disk II controller's GCR nibble stream at
// all - the real ROM's own ("this far" already correct and running) sequential-sector-read has
// already decoded sectors 1..sectorCount into $0900, $0A00, ... by the time control reaches
// $0801, with none of the GCR-decode defects an earlier version of this file had to work around
// by hand (see docs/known-bugs.md's own `--format=a2boot` entry for that whole, now-obsolete
// story: a from-scratch 6-and-2 GCR decoder that got progressively faster and more correct, but
// never found room, within this sector's own 256-byte budget, to reconstruct the low 2 bits of
// every loaded byte - which turns out to be fatal, not cosmetic, for loading *executable* 6502
// code: a byte with the wrong low 2 bits is, in general, a completely different opcode).
// All this code has to do is copy those already-correctly-decoded bytes from $0900+ to
// entryAddress - entryAddress's own low byte is assumed to be 0 (every current caller - stage
// 1's own $2000, stage 2's own $4000 - already satisfies this; nothing here checks it) - and jump
// there.
// ---------------------------------------------------------------------------------------------
std::vector<uint8_t> buildApple2BootSector(uint32_t entryAddress, uint32_t sectorCount) {
    if (sectorCount < kMinSectors || sectorCount > kMaxSectors) {
        throw std::runtime_error("buildApple2BootSector: sectorCount " + std::to_string(sectorCount) +
                                  " is outside [1,15]");
    }

    uint32_t entryHi = (entryAddress >> 8) & 0xFF;

    std::ostringstream a;
    a << "org 0x801\n"  // byte 0 ($0800) is the real ROM's own sector-count prefix - see this
                        // file's own header comment - not part of this assembled code at all.
         "srcLo = 0\n"
         "srcHi = 1\n"
         "dstLo = 2\n"
         "dstHi = 3\n"
         "_start:\n"
         "    sei\n"
         // Source: $0900 (track 0 sector 1, right after this boot sector's own $0800-$08FF) -
         // sequential from there, one page per sector, exactly where the real ROM's own
         // sequential-sector-read (this file's own header comment) already placed everything.
         "    ldai 0\n"
         "    stazp srcLo\n"
         "    ldai 9\n"
         "    stazp srcHi\n"
         // Destination: entryAddress, assumed page-aligned (own header comment).
         "    ldai 0\n"
         "    stazp dstLo\n"
         "    ldai "
      << entryHi
      << "\n"
         "    stazp dstHi\n"
         "    ldxi "
      << sectorCount
      << "\n"
         // Copies exactly 256 bytes via (zp),Y wrapping Y 0->255->0 (iny/bne), the same "no
         // separate end check needed" trick src/bootloader/trs80/Trs80BootSector.cpp's own copy
         // loop and this file's own previous version both already relied on, then advances both
         // pointers one page and loops for the next sector. X (the sector countdown) and Y (the
         // byte-within-sector countdown) are independent - decrementing X doesn't disturb Y and
         // vice versa, so this needs no save/restore across the inner loop.
         "copySector:\n"
         "    ldyi 0\n"
         "copyByte:\n"
         "    ldaind srcLo\n"
         "    staind dstLo\n"
         "    iny\n"
         "    bne copyByte\n"
         "    inczp srcHi\n"
         "    inczp dstHi\n"
         "    dex\n"
         "    bne copySector\n"
         "    jmp "
      << entryAddress
      << "\n"
         // Pads out to exactly 255 bytes (not 256 - see this file's own header comment on byte 0)
         // since `org 0x801` ($-$$ is the byte count emitted since the org line, not an absolute
         // address - see M6502Assembler.cpp's own `$`/`$$` resolution). An oversized body here
         // makes this count underflow, which the assembler's own `times` guard turns into a
         // thrown std::runtime_error rather than silently emitting a huge pad or truncating.
         "times (0xFF-($-$$)) db 0\n";

    std::vector<uint8_t> bytes;
    {
        std::string assembled = assembleM6502(a.str());
        // Byte 0 is the real ROM's own sector-count prefix (see this file's own header
        // comment), prepended here rather than assembled: it's consumed by the ROM itself
        // before jumping to $0801, never executed as part of this code.
        bytes.push_back(static_cast<uint8_t>(sectorCount + 1));
        bytes.insert(bytes.end(), assembled.begin(), assembled.end());
    }
    if (bytes.size() != 256) {
        throw std::runtime_error("buildApple2BootSector: generated boot sector is " +
                                  std::to_string(bytes.size()) + " bytes, not the required 256");
    }
    return bytes;
}

}  // namespace rcc
