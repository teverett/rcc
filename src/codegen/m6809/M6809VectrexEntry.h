#pragma once

#include <cstdint>

namespace rcc {

// The GCE Vectrex cartridge header the BIOS reads at $0000 before running anything else (see
// VectrexFormat.h for the one field - the "g GCE" marker at offset 0 - this project verifies).
// Field layout, from the `cartridge_t` struct in gtoal.com's vbcc porting notes
// (https://gtoal.com/vectrex/vide-pi5-cli/vbcc-notes.txt) and the BIOS's own Warm_Start code:
//   offset  0, 11 bytes: copyright string, must start "g GCE" and end $80
//   offset 11,  2 bytes: pointer to title music (0 = BIOS default tune)
//   offset 13,  1 byte : title height (signed)
//   offset 14,  1 byte : title width
//   offset 15,  1 byte : title y position (signed)
//   offset 16,  1 byte : title x position (signed)
//   offset 17,  N bytes: title string, ending $80 then $00
// The BIOS jumps to the byte after that $00, where `_start` follows. Every rcc-built Vectrex
// program shares this one header and title; a C program cannot customize it.
inline constexpr const char *kVectrexHeaderAsm =
    "header:\n"
    // "g GCE 2024", terminated by $80
    "    db 0x67, 0x20, 0x47, 0x43, 0x45, 0x20, 0x32, 0x30, 0x32, 0x34, 0x80\n"
    "    dw 0\n"     // music pointer: 0 = BIOS default tune
    "    db 0xF8\n"  // title height: -8
    "    db 0x50\n"  // title width: 80
    "    db 0xF0\n"  // title y: -16
    "    db 0xB8\n"  // title x: -72
    // "RCC", terminated by $80, $00
    "    db 0x52, 0x43, 0x43, 0x80, 0x00\n";

// Vec_Default_Stk ($CBEA), the stack top the BIOS's own Start routine uses: the RAM above it holds
// the high score, the RAM interrupt vectors and the cold-start flag.
inline constexpr uint32_t kVectrexStackTop = 0xCBEA;

}  // namespace rcc
