#pragma once

#include <cstdint>
#include <sstream>
#include <string>

namespace rcc {

// MSX memory map as a cartridge's INIT routine sees it (MSX2 Technical Handbook, Chapter 1
// Figure 1.4 and Figure 1.7, Chapter 2 section 3.1, Chapter 5 section 7.3): the BIOS ROM in page 0
// ($0000-$3FFF), the cartridge in page 1 ($4000-$7FFF), and RAM in page 3 ($C000-$FFFF) on every
// MSX, since the BIOS's own system work area lives at $F380-$FFFF. Stand-alone cartridge software
// may use any RAM below $F380. Page 2 RAM exists only on machines with 32KB or more, so a
// program's writable globals and scratch cells are `ram` labels (see Z80Assembler.h) placed from
// kMsxRamBase, in page 3, and the stack grows down from kMsxStackTop, the bottom of the BIOS work
// area.
constexpr uint32_t kMsxCartridgeBase = 0x4000;
constexpr uint32_t kMsxRamBase = 0xC000;
constexpr uint32_t kMsxStackTop = 0xF380;
// RAM a program's globals and scratch cells may use; the rest is left to the stack.
constexpr uint32_t kMsxRamDataLimit = 0xF000;

// The cartridge header the BIOS looks for at $4000 (Handbook Chapter 5 Figure 5.48): ID "AB", then
// the INIT, STATEMENT, DEVICE and TEXT pointers. Only INIT is used; the BIOS calls it with the
// BIOS ROM still in page 0, so the program reaches every BIOS routine with a plain `call`.
inline std::string z80MsxHeaderAsm() {
    return "sig: db 65, 66\n"
           "init: dw _start\n"
           "statement: dw 0\n"
           "device: dw 0\n"
           "text: dw 0\n";
}

// The header followed by `_start`, laid out from the cartridge's first byte (the caller emits the
// `org`). `_start` points SP at kMsxStackTop, clears kMsxRamBase up to it (RAM contents are
// undefined at power-on, so every zero-initialized global reads 0 only after this), runs
// `initCalls` (calls to the objects' renamed kZ80RamInitLabel routines), calls `main` and parks in
// `halt`. Interrupts stay as the BIOS left them, so its interrupt handler keeps running.
inline std::string z80MsxEntryAsm(const std::string &initCalls) {
    std::ostringstream out;
    out << z80MsxHeaderAsm() << "_start:\n"
        << "    ld sp, " << kMsxStackTop << "\n"
        << "    ld hl, " << kMsxRamBase << "\n"
        << "    ld de, " << (kMsxRamBase + 1) << "\n"
        << "    ld bc, " << (kMsxStackTop - kMsxRamBase - 1) << "\n"
        << "    ld [hl], 0\n"
        << "    ldir\n"
        << initCalls << "    call fn_main\n"
        << "    ld hl, [ac]\n"
        << "halt:\n"
        << "    jp halt\n";
    return out.str();
}

}  // namespace rcc
