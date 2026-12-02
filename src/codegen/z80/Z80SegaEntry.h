#pragma once

#include <cstdint>
#include <sstream>
#include <string>

namespace rcc {

// Sega Master System / Game Gear memory map (SMS Power!, "Memory map", which gives one table for
// the Master System, Mark III and Game Gear): cartridge ROM $0000-$BFFF, 8KB of system RAM at
// $C000-$DFFF mirrored at $E000-$FFFF, and the Sega mapper's control registers at $FFFC-$FFFF,
// which a write to the mirror also reaches. A cartridge's code and constant data stay in ROM; every writable
// global and scratch cell is a `ram` label (see Z80Assembler.h), placed from kSegaRamBase upward.
// The stack grows down from kSegaStackTop, which keeps it clear of $DFFC-$DFFF, the RAM behind
// the mapper registers' mirror.
constexpr uint32_t kSegaRamBase = 0xC000;
constexpr uint32_t kSegaStackTop = 0xDFF0;
// RAM a program's globals and scratch cells may use; the rest is left to the stack.
constexpr uint32_t kSegaRamDataLimit = 0xDC00;

// The Z80's IM 1 maskable-interrupt entry point and its NMI entry point.
constexpr uint32_t kSegaIrqVector = 0x38;
constexpr uint32_t kSegaNmiVector = 0x66;

// The Master System's Pause button drives the Z80's NMI line (SMS Power!, "Pause button"). With
// `pauseCounter`, the NMI handler increments this one-byte RAM cell (wrapping at 256) instead of
// only returning, so a program can poll for presses; src/rt/sms/ reads it as the C global
// `sega_pause_count`.
constexpr const char *kSegaPauseCountLabel = "g_sega_pause_count";

// The entry sequence, laid out from address $0000 (the caller emits the `org`): `di`, `im 1`
// and a jump to `_start`, zero padding up to the IM 1 vector at $0038, a handler there that reads
// the VDP status port ($BF, which clears the VDP's pending interrupt) and returns with interrupts
// re-enabled, zero padding up to $0066, and the NMI handler: `retn`, or with `pauseCounter` an
// increment of kSegaPauseCountLabel (a `ram 1` cell this sequence reserves) followed by `retn`.
//
// `_start` points SP at kSegaStackTop, clears all of RAM below it (so every zero-initialized
// global reads 0), runs `initCalls` (calls to the objects' renamed kZ80RamInitLabel routines),
// calls `main` and parks in `halt`.
inline std::string z80SegaEntryAsm(const std::string &initCalls, bool pauseCounter = false) {
    std::ostringstream out;
    out << "    di\n"
        << "    im 1\n"
        << "    jp _start\n";
    auto pad = [&out](uint32_t from, uint32_t to) {
        out << "    db ";
        for (uint32_t a = from; a < to; a++) out << "0" << (a + 1 < to ? ", " : "\n");
    };
    pad(6, kSegaIrqVector);
    out << "sega_irq:\n"
        << "    push af\n"
        << "    in a, [191]\n"
        << "    pop af\n"
        << "    ei\n"
        << "    reti\n";
    pad(kSegaIrqVector + 7, kSegaNmiVector);
    out << "sega_nmi:\n";
    if (pauseCounter) {
        out << "    push af\n"
            << "    ld a, [" << kSegaPauseCountLabel << "]\n"
            << "    inc a\n"
            << "    ld [" << kSegaPauseCountLabel << "], a\n"
            << "    pop af\n";
    }
    out << "    retn\n";
    if (pauseCounter) out << kSegaPauseCountLabel << ": ram 1\n";
    out
        << "_start:\n"
        << "    ld sp, " << kSegaStackTop << "\n"
        << "    ld hl, " << kSegaRamBase << "\n"
        << "    ld de, " << (kSegaRamBase + 1) << "\n"
        << "    ld bc, " << (kSegaStackTop - kSegaRamBase - 1) << "\n"
        << "    ld [hl], 0\n"
        << "    ldir\n"
        << initCalls << "    call fn_main\n"
        << "    ld hl, [ac]\n"
        << "halt:\n"
        << "    jp halt\n";
    return out.str();
}

}  // namespace rcc
