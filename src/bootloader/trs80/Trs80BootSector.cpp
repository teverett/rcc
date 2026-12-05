#include "Trs80BootSector.h"

#include <sstream>
#include <stdexcept>

#include "codegen/z80/Z80Assembler.h"

namespace rcc {

namespace {
constexpr uint32_t kSectorsPerTrack = 10;
constexpr uint32_t kMinSectors = 1;
constexpr uint32_t kModel1MaxSectors = kSectorsPerTrack - 1;  // sectors 1..9 (0 is this boot sector)
constexpr uint32_t kModel3MaxSectors = kSectorsPerTrack - 2;  // sectors 2..9 (1 is this boot sector)
constexpr uint32_t kMaxEntryAddress = 0xFFFF;

// Both models' FDC is a WD179x-family chip (WD1771 on a Model I, WD1793 on a Model III),
// software-compatible for the three commands this uses: Restore (0x0B), Read Sector (0x8C, the
// settling-delay-enabled form - see that write site's own comment for why) and Force Interrupt
// (0xD0) - confirmed identical across a real Model I NEWDOS/80 and a real Model
// III NEWDOS/80 boot-sector disassembly, both using these same byte values against their own
// model's FDC (those two real boot sectors also use Seek, 0x1B, to reach a track other than 0;
// this generator never does, since it only ever reads track 0 - v1 scope, no track-stepping - so
// Restore, which seeks to track 0 and zeroes the track register as a side effect, substitutes
// for it with no separate Seek needed). Status bit 0 is BUSY, bit 1 is DRQ (a data byte is
// ready/wanted) on both models too. Model III's own historical boot sector adds an NMI-driven,
// unpolled transfer loop (an `ini`-based block read with no per-byte DRQ check) and a
// double-density drive-select value - this generator instead polls DRQ before every byte on both
// models (slower, but one less unverified timing assumption) and selects single density, the one
// setting a Model I's WD1771 (no double-density support at all) and a Model III's WD1793 (which
// supports it) can both read.
//
// Everything above is reconstructed from two real DOS boot-sector disassemblies (a Model I
// NEWDOS/80 v2.0 and a Model III NEWDOS/80 v2.0 BOOT/SYS), not from a datasheet or a running
// machine/emulator - see docs/known-bugs.md's own entry on exactly what's unverified here.
struct Registers {
    uint32_t driveSelect;  // Model I only: memory-mapped drive-select latch
    uint32_t cmdStatus;
    uint32_t track;
    uint32_t sector;
    uint32_t data;
    uint32_t driveSelectPort;  // Model III only: port-mapped drive/side/density select
};

// `read`/`write` emit this model's own addressing mode for accessing one FDC register (or, on a
// Model III, the drive-select port) - memory-mapped (`ld a,[addr]` / `ld [addr],a`) on a Model I,
// port-mapped (`in a,[port]` / `out [port],a`) on a Model III.
std::string read(bool portMapped, uint32_t addr) {
    std::ostringstream a;
    if (portMapped) a << "    in a, [" << addr << "]\n";
    else a << "    ld a, [" << addr << "]\n";
    return a.str();
}

std::string write(bool portMapped, uint32_t addr, const std::string &valueExpr) {
    std::ostringstream a;
    a << "    ld a, " << valueExpr << "\n";
    if (portMapped) a << "    out [" << addr << "], a\n";
    else a << "    ld [" << addr << "], a\n";
    return a.str();
}

}  // namespace

std::vector<uint8_t> buildTrs80BootSector(Trs80Model model, uint32_t entryAddress, uint32_t sectorCount) {
    bool isModel3 = model == Trs80Model::Model3;
    uint32_t maxSectors = isModel3 ? kModel3MaxSectors : kModel1MaxSectors;
    if (sectorCount < kMinSectors || sectorCount > maxSectors) {
        throw std::runtime_error("buildTrs80BootSector: sectorCount " + std::to_string(sectorCount) +
                                  " is outside [1," + std::to_string(maxSectors) + "]");
    }
    if (entryAddress > kMaxEntryAddress) {
        throw std::runtime_error("buildTrs80BootSector: entryAddress " + std::to_string(entryAddress) +
                                  " does not fit in 16 bits");
    }

    // Model I: memory-mapped at $37EC (cmd/status), $37ED (track), $37EE (sector), $37EF (data),
    // $37E1 (drive select). Model III: port-mapped at $F0/$F1/$F2/$F3, $F4 (drive/side/density
    // select) - both confirmed against real boot-sector disassemblies (see this file's own
    // top-of-file comment).
    Registers regs = isModel3 ? Registers{0, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4}
                               : Registers{0x37E1, 0x37EC, 0x37ED, 0x37EE, 0x37EF, 0};
    // Model I's ROM loads track 0/sector 0 to $4200; Model III's own ROM loads track 0/sector 1
    // to $4300 - both fixed by the real ROM's own boot convention, not something this generator
    // chooses. The first sector this code itself reads is therefore sector 1 on a Model I disk
    // (0 is this boot sector) and sector 2 on a Model III disk (1 is this boot sector; sector 0
    // is left unused rather than special-cased into the loop below).
    uint32_t loadAddress = isModel3 ? 0x4300 : 0x4200;
    uint32_t firstSector = isModel3 ? 2 : 1;

    std::ostringstream a;
    a << "org " << loadAddress << "\n"
         "_start:\n"
         "    di\n";
    if (isModel3) {
        // Drive 0, side 0, single density (bit 7 = 0), no wait states, no write precompensation.
        a << write(/*portMapped=*/true, regs.driveSelectPort, "1");
    } else {
        a << write(/*portMapped=*/false, regs.driveSelect, "1");  // drive 0, side 0
    }
    a << write(isModel3, regs.cmdStatus, "0xD0")  // Force Interrupt: clear any command the ROM left running
      << "    ld hl, " << entryAddress << "\n"
         "    ld [dest], hl\n"
         "    ld a, " << firstSector << "\n"
         "    ld [sector], a\n"
         "    ld a, " << sectorCount << "\n"
         "    ld [remaining], a\n"
         "next_sector:\n"
         "    ld a, [remaining]\n"
         "    or a\n"
         "    jp z, boot_ok\n"
         "    ld a, 10\n"
         "    ld [retries], a\n"
         "try_again:\n"
      << write(isModel3, regs.cmdStatus, "0x0B")  // Restore - seeks to track 0 and sets the track
                                                   // register to 0; this format never targets any
                                                   // other track (v1 scope), so Restore substitutes
                                                   // for a Seek here with no separate Seek needed
      << "wait_restore:\n"
      << read(isModel3, regs.cmdStatus) <<
         "    bit 0, a\n"
         "    jp nz, wait_restore\n"
      << write(isModel3, regs.sector, "[sector]")
      // Read Sector (0x80 base) with bit 2 (E, settling delay) set: 0x8C, not the settle-free
      // 0x88 this generator used before. Confirmed this session, directly in MAME: without E set,
      // the WD1771 never raises DRQ and BUSY never clears at all (not even an error, no matter
      // how long the drive spins) - a MAME memory-read tap on the status register showed it stuck
      // at 0x01 (BUSY only) indefinitely. With E set, the command actually completes - a MAME
      // memory-write poke test (forcing the controller to reissue the same read with 0x8C instead)
      // got a real status response (no longer hung) immediately. The real WD1771 needs this delay
      // to let the head settle/drive spin up to speed before it starts hunting for a sector ID;
      // this generator previously assumed the motor-on write alone was enough, which it isn't.
      << write(isModel3, regs.cmdStatus, "0x8C")
      // HL holds `dest` for the whole byte-transfer loop below, not reloaded from memory on every
      // byte the way it used to be - confirmed this session, directly in MAME: the WD1771's own
      // FM/single-density data rate gives this loop roughly 64us per byte (~117 Z80 cycles at a
      // Model I's 1.774MHz), and the old per-byte `ld hl,[dest]`/`ld [dest],hl` round trip alone
      // cost 32 of those cycles - enough, on top of everything else the loop already does, to push
      // it over budget and lose data on every single read (confirmed via a MAME memory-read tap on
      // the status register: Lost Data on every attempt, all 10 retries, every single boot). `jr`,
      // not `jp`, on both conditional branches below saves 3 more cycles on the (far more common)
      // not-taken path of each. `dest` itself is written back to memory only once, after this
      // sector's own transfer ends (read_done below) - nothing else touches it mid-sector.
      << "    ld hl, [dest]\n"
         "wait_drq:\n"
      << read(isModel3, regs.cmdStatus) <<
         "    bit 0, a\n"
         "    jr z, read_done\n"
         "    bit 1, a\n"
         "    jr z, wait_drq\n"
      << read(isModel3, regs.data) <<
         "    ld [hl], a\n"
         "    inc hl\n"
         "    jr wait_drq\n"
         "read_done:\n"
         "    ld [dest], hl\n"
      << read(isModel3, regs.cmdStatus) <<
         "    and 0x1C\n"  // Lost Data / CRC Error / Record Not Found
         "    jp z, sector_ok\n"
         "    ld hl, retries\n"
         "    ld a, [hl]\n"
         "    dec a\n"
         "    ld [hl], a\n"
         "    jp z, boot_fail\n"
         "    jp try_again\n"
         "sector_ok:\n"
         "    ld a, [sector]\n"
         "    inc a\n"
         "    ld [sector], a\n"
         "    ld hl, remaining\n"
         "    ld a, [hl]\n"
         "    dec a\n"
         "    ld [hl], a\n"
         "    jp next_sector\n"
         "boot_ok:\n"
         "    jp " << entryAddress << "\n"
         "boot_fail:\n"
         "halt_loop:\n"
         "    halt\n"
         "    jp halt_loop\n"
         "dest: dw 0\n"
         "sector: db 0\n"
         "remaining: db 0\n"
         "retries: db 0\n";

    std::string assembled = assembleZ80(a.str());
    std::vector<uint8_t> bytes(assembled.begin(), assembled.end());
    if (bytes.size() > 256) {
        throw std::runtime_error("buildTrs80BootSector: generated boot sector is " + std::to_string(bytes.size()) +
                                  " bytes, over the 256-byte sector budget");
    }
    bytes.resize(256, 0);
    return bytes;
}

}  // namespace rcc
