#pragma once

#include <cstdint>
#include <sstream>
#include <string>

namespace rcc {

// ColecoVision memory map (ColecoVision Coding Guide, "OS 7' Listing" appendix): BIOS ROM
// $0000-$1FFF, cartridge ROM $8000-$FFFF, and 1KB of RAM at $7000-$73FF, mirrored through all of
// $6000-$7FFF. A cartridge's code and constant data stay in ROM; every writable global and
// scratch cell is a `ram` label (see Z80Assembler.h), placed from kColecoRamBase upward, and the
// stack grows down from kColecoStackTop.
constexpr uint32_t kColecoRamBase = 0x7000;
constexpr uint32_t kColecoStackTop = 0x7400;
// RAM a program's globals and scratch cells may use; the rest is left to the stack.
constexpr uint32_t kColecoRamDataLimit = 0x7300;

// Code label of the routine that copies each initialized RAM global's ROM image into place. Every
// object defining one gets it renamed and called by the entry sequence before `main`.
constexpr const char *kZ80RamInitLabel = "__ram_init";

// Shown by the BIOS's logo screen in the form "LINE2/LINE1/YEAR".
constexpr const char *kColecoGameName = "RCC/C PROGRAM/2026";

// The cartridge header and entry sequence, laid out from the cartridge's first byte at $8000 (the
// caller emits the `org`). Header fields, in the BIOS's own order: the test bytes $AA,$55 (this
// order makes the BIOS show its logo screen, which also leaves Graphics Mode I set up with its
// ASCII font loaded; $55,$AA would skip both), four pointers only the BIOS's own sprite and
// controller routines read, the START_GAME pointer at $800A, six RST soft vectors, the maskable
// interrupt soft vector and the NMI soft vector at $8021 (each three bytes, here `ret`/`reti`/
// `retn` so a stray interrupt returns at once), then the logo screen's GAME_NAME text at $8024.
//
// `_start` clears all 1KB of RAM (so every zero-initialized global reads 0), runs `initCalls`
// (calls to the objects' renamed kZ80RamInitLabel routines), calls `main` and parks in `halt`.
inline std::string z80ColecoEntryAsm(const std::string &initCalls) {
    std::ostringstream out;
    out << "cart_test: db 0xAA, 0x55\n"
        << "cart_local_spr_table: dw 0\n"
        << "cart_sprite_order: dw 0\n"
        << "cart_work_buffer: dw 0\n"
        << "cart_controller_map: dw 0\n"
        << "cart_start_game: dw _start\n";
    for (int i = 1; i <= 6; i++) out << "cart_rst_" << (8 * i) << ": db 0xC9, 0, 0\n";
    out << "cart_irq: db 0xED, 0x4D, 0\n"
        << "cart_nmi: db 0xED, 0x45, 0\n"
        << "cart_game_name: db ";
    for (const char *p = kColecoGameName; *p; p++) {
        out << static_cast<int>(static_cast<unsigned char>(*p)) << (p[1] ? ", " : "\n");
    }
    out << "_start:\n"
        << "    di\n"
        << "    ld sp, " << kColecoStackTop << "\n"
        << "    ld hl, " << kColecoRamBase << "\n"
        << "    ld de, " << (kColecoRamBase + 1) << "\n"
        << "    ld bc, " << (kColecoStackTop - kColecoRamBase - 1) << "\n"
        << "    ld [hl], 0\n"
        << "    ldir\n"
        << initCalls << "    call fn_main\n"
        << "    ld hl, [ac]\n"
        << "halt:\n"
        << "    jp halt\n";
    return out.str();
}

}  // namespace rcc
