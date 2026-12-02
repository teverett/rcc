#pragma once

#include <cstdint>
#include <memory>

#include "codegen/w65816/W65816Assembler.h"
#include "linker/Linker.h"

namespace rcc {

// Builds a GenericLinker for the WDC 65C816/SNES: code and read-only data are placed from
// kW65816BaseAddress (a LoROM cartridge's first bank). The pseudo-registers (ptr/ac/bc/cx/dx/sp/
// fp/wac/wbc/wtmp/wtmp2) are fixed compile-time equates, identical in every object (including
// this linker's own synthesized entry object) - see W65816Codegen.cpp's own comment on why they
// can't be WRAM `ram` reservations the way the globals below are. Every object's WRAM `ram`
// reservations (its own globals - see W65816Assembler.h's own `rambase`/`ram` comment) are
// placed starting right after those equates, in bank 0's own low page, $0000-$1FFF - LoROM's
// fixed hardware mirror of the console's real WRAM (see W65816Codegen.h's "SINGLE BANK ONLY"
// comment). The entry object switches the CPU out of 6502-compatible emulation mode into native
// mode with a 16-bit accumulator and 16-bit X/Y, and - mirroring Z80CartridgeLinker.cpp's
// identical mechanism for z80-sms/coleco/msx - calls every linked object's own WRAM-initializer
// routine (copying each object's nonzero-initialized globals out of ROM) before `main` runs.
//
// Fails the link if the objects' combined WRAM reservations (pseudo-registers plus every
// object's globals) would leave less than kW65816StackHeadroom bytes below the 8KB WRAM mirror
// for the software call-frame stack and the real hardware stack to grow into.
std::unique_ptr<TargetLinker> makeW65816Linker(uint32_t baseAddress = kW65816BaseAddress);

}  // namespace rcc
