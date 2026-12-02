#pragma once

#include <cstdint>
#include <sstream>
#include <string>

namespace rcc {

// Game Boy memory map (Pan Docs, "Memory Map"): cartridge ROM bank 0 at $0000-$3FFF, switchable
// ROM bank(s) at $4000-$7FFF (this backend never switches banks - a program is a single 32KB,
// non-banked "ROM ONLY" cartridge; see docs/known-bugs.md), Work RAM at $C000-$DFFF, and the
// cartridge header itself at $0100-$014F (GameboyRomFormat.h writes its fixed fields; this entry
// sequence only needs to leave the Nintendo logo bytes and the entry jump target in place - the
// title/checksum/etc. fields are filled in by the file format writer, not generated code). Every
// writable global and scratch cell is a `ram` label (see SM83Assembler.h), placed from
// kGameboyRamBase upward; the stack grows down from kGameboyStackTop, the top of Work RAM, well
// clear of the handful of globals a typical program needs.
constexpr uint32_t kGameboyCartridgeBase = 0x0000;
constexpr uint32_t kGameboyRamBase = 0xC000;
constexpr uint32_t kGameboyStackTop = 0xE000;
// RAM a program's globals and scratch cells may use; the rest is left to the stack.
constexpr uint32_t kGameboyRamDataLimit = 0xDE00;

// Code label of the routine that copies each initialized RAM global's ROM image into place. Every
// object defining one gets it renamed and called by the entry sequence before `main`.
constexpr const char *kSM83RamInitLabel = "__ram_init";

// The cartridge header's fixed, non-computed bytes (Pan Docs, "The Cartridge Header"): the
// Nintendo logo bitmap at $0104-$0133, checked by the console's boot ROM against this exact
// public constant before it will run the cartridge at all. GameboyRomFormat.h writes this same
// bitmap into the header it produces; this copy is what a plain `--format=raw` image (no header
// writer involved) still needs at the right offset to boot on real hardware or an emulator.
constexpr uint8_t kGameboyLogo[48] = {
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B, 0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
    0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E, 0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
    0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC, 0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E,
};

// The entry sequence, laid out from the cartridge's first byte at $0000 (the caller emits the
// `org`): `nop`/`jp start` at $0100 (where the console's boot ROM hands off control), the logo
// bitmap and zero padding up to $0150 (past the rest of the header, which GameboyRomFormat.h
// fills in on top of this when writing a real cartridge image), then `start`.
//
// `start` disables interrupts (a program that wants one enables it explicitly via the runtime -
// see src/rt/gameboy/), points SP at kGameboyStackTop, zero-fills all of Work RAM below it (there
// is no LDIR on this chip - see SM83Codegen.h's own header comment - so this is its own small
// loop using the auto-increment `[hli]` write to advance the destination pointer), runs
// `initCalls` (calls to the objects' renamed kSM83RamInitLabel routines), calls `main`, and parks
// in a `jp` to itself - there is nowhere else for a Game Boy program to "exit" to.
inline std::string sm83GameboyEntryAsm(const std::string &initCalls) {
    std::ostringstream out;
    // $0000-$00FF: unused by a cartridge (this address range holds the console's own internal
    // boot ROM only while it's running, before handing off control) - padded with zero bytes
    // since the entry point real hardware and every emulator jumps to after booting is fixed at
    // $0100, not $0000, which is where this object is laid out from (`org 0`).
    for (int row = 0; row < 16; row++) {
        out << "    db ";
        for (int col = 0; col < 16; col++) out << "0" << (col < 15 ? ", " : "\n");
    }
    // $0100: NOP; $0101-$0103: JP start (the assembler resolves the address - there's no need to
    // land `start` at any particular offset, only to reserve the logo and title/flags bytes
    // between here and there at their documented fixed offsets).
    out << "    nop\n"
        << "    jp start\n";
    // $0104-$0133: the logo bitmap.
    out << "    db ";
    for (int i = 0; i < 48; i++) out << static_cast<int>(kGameboyLogo[i]) << (i + 1 < 48 ? ", " : "\n");
    // $0134-$014F: title, licensee code, cartridge/ROM/RAM-size bytes, destination code, mask ROM
    // version and both checksums - left zeroed here; GameboyRomFormat.h overwrites this whole
    // region with real values (and computes both checksums over the finished image) when writing
    // an actual cartridge file. A plain `--format=raw` dump keeps it zeroed.
    constexpr int kHeaderTailBytes = 0x14F - 0x134 + 1;
    out << "    db ";
    for (int i = 0; i < kHeaderTailBytes; i++) out << "0" << (i + 1 < kHeaderTailBytes ? ", " : "\n");
    out << "start:\n"
        << "    di\n"
        << "    ld sp, " << kGameboyStackTop << "\n"
        << "    ld hl, " << kGameboyRamBase << "\n"
        << "    ld bc, " << (kGameboyStackTop - kGameboyRamBase) << "\n"
        << "clear_loop:\n"
        << "    ld a, b\n"
        << "    or c\n"
        << "    jp z, clear_done\n"
        << "    xor a\n"
        << "    ld [hli], a\n"
        << "    dec bc\n"
        << "    jp clear_loop\n"
        << "clear_done:\n"
        << initCalls << "    call fn_main\n"
        << "    ld a, [ac]\n"
        << "    ld l, a\n"
        << "    ld a, [ac+1]\n"
        << "    ld h, a\n"
        << "halt_loop:\n"
        << "    jp halt_loop\n";
    return out.str();
}

}  // namespace rcc
