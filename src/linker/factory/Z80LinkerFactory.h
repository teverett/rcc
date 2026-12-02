#pragma once

#include <cstdint>
#include <memory>

#include "codegen/z80/Z80Assembler.h"
#include "linker/Linker.h"

namespace rcc {

// Assembly defining every memory cell Z80Codegen.cpp's generate() declares only in whole-program
// mode: the ac/_bc/cx/dx/ptr pseudo-registers and the wide (`long`/`long long`) scratch cells
// wa*/wb*/wr*/wret*/wacc. Every Z80 linker's entry object ends with it, since a separately
// compiled object only references these cells via external relocation.
extern const char *const kZ80SharedCellsAsm;

// Builds a GenericLinker for Z80: Abs16 relocations, and a synthesized entry object (set up the
// stack, `call fn_main`, halt, then kZ80SharedCellsAsm).
//
// A non-default `baseAddress` links at somewhere other than the ordinary `kZ80BaseAddress`
// ($8000) - needed for `--format=sms`/`--format=gg` (see src/fileformat/smsrom/SmsRomFormat.h),
// since a Master System/Game Gear cartridge's ROM window starts at $0000, not $8000. Safe at any
// address, since this backend's shared pseudo-registers/frame storage live in the entry object's
// own `.data`, placed by the linker wherever the rest of the program lands - there's no fixed
// zero-page-style region baked into the codegen the way `M6502Codegen.h`'s is.
std::unique_ptr<TargetLinker> makeZ80Linker(uint32_t baseAddress = kZ80BaseAddress);

// Builds a GenericLinker for `--target=z80-kaypro`: same Z80 instruction set/relocations as
// plain `z80`, but based at $0100 with a CP/M `.com`-style entry object (no stack setup, `jp 0`
// instead of a halt loop) and only the plain container formats (`.com` has no header to write,
// so there's no dedicated `--format` the way `z80-coleco`'s `colecorom` is - see
// src/rt/kaypro/kaypro.h's own header comment).
std::unique_ptr<TargetLinker> makeZ80KayproLinker();

// Builds a GenericLinker for `--target=z80-einstein`: the same CP/M `.com` entry/exit shape as
// `makeZ80KayproLinker()` above - Xtal DOS, the Tatung Einstein's own native disk operating
// system, is documented as CP/M-compatible (see src/rt/einstein/einstein.h's own header comment),
// so a program it loads follows the identical CP/M 2.2 convention: based at $0100, no stack
// setup, `jp 0` to return.
std::unique_ptr<TargetLinker> makeZ80EinsteinLinker();

}  // namespace rcc
