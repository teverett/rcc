#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "fileformat/ObjectFile.h"

namespace rcc {

// Custom, unregistered COFF machine ID for STM8 (no real one exists).
constexpr uint16_t kSTM8CoffMachine = 0x5708;

// Memory map of the STM8S208 (the device ucsim's `sstm8` simulates by default): program flash
// from 0x8000, whose first 128 bytes are the 32-entry interrupt vector table (entry 0 is the
// reset vector), and 6KB of RAM at 0x0000-0x17FF whose top 1KB is the hardware stack (SP starts
// at 0x17FF). A linked or whole-program image is the flash contents from kSTM8BaseAddress on.
constexpr uint32_t kSTM8BaseAddress = 0x8000;
constexpr uint32_t kSTM8VectorCount = 32;
// 16-bit CALL/JP only reach the first 64KB, so code and flash data end below this address.
constexpr uint32_t kSTM8FlashEnd = 0x10000;
constexpr uint32_t kSTM8RamBase = 0x0000;
constexpr uint32_t kSTM8RamEnd = 0x1800;
constexpr uint32_t kSTM8StackTop = 0x17FF;
// The software frame stack (see STM8Codegen.h) grows down from here, below the hardware stack.
constexpr uint32_t kSTM8FrameStackTop = 0x1400;
// Globals and the shared cells below may use RAM from kSTM8RamBase up to this address; the rest
// is frame stack and hardware stack.
constexpr uint32_t kSTM8RamDataLimit = 0x1000;

// The fixed RAM cells every function shares (name, bytes). The whole-program entry sequence and
// STM8LinkerFactory.cpp's entry object both declare exactly these.
inline const std::vector<std::pair<std::string, int>> &stm8SharedCells() {
    static const std::vector<std::pair<std::string, int>> cells = {
        {"ac", 2},  {"bc", 2},  {"cx", 2},  {"dx", 2},  {"ptr", 2}, {"fp", 2},  {"fsp", 2},
        {"mc", 2},  {"lc", 1},  {"sg", 1},  {"wa0", 2}, {"wa1", 2}, {"wa2", 2}, {"wa3", 2},
        {"wb0", 2}, {"wb1", 2}, {"wb2", 2}, {"wb3", 2}, {"wc0", 2}, {"wc1", 2}, {"wc2", 2},
        {"wc3", 2},
    };
    return cells;
}

// Each separately compiled object's global-initializer routine; the linker renames it per object
// and calls every one before `main`.
constexpr const char *kSTM8InitLabel = "__init";

// Big-endian 16-bit additive relocation (RelocKinds::patchAbs16BE): against a symbol, or against
// ".." (this object's flash base) or "..d" (its RAM base) for a label defined in the same object.
constexpr uint16_t kSTM8RelocAbs16 = 1;
// Big-endian 24-bit additive relocation for extended addresses (INT, CALLF, JPF, LDF).
constexpr uint16_t kSTM8RelocAbs24 = 2;

// Two-pass in-process assembler for the STM8 instruction set as defined in ST's PM0044 ("STM8
// CPU programming manual"), in ST syntax: `ld a,#$55`, `ld a,($10,x)`, `ldw x,(3,sp)`,
// `ld a,[ptr.w]`, `ld a,([ptr.w],x)`, `ldf a,($500000,y)`, `btjt $5000,#3,L`, `callf far`.
// Every mnemonic, addressing mode and alias in the manual is accepted (SLA/SLAW for SLL/SLLW,
// JRT for JRA, JRC/JRNC for JRULT/JRUGE, DIV X,Y for DIVW); forms the manual says don't exist
// (CPW Y,(off,SP), LDW Y,[longptr.w], a Y-indexed long-pointer indirect, ...) are errors.
//
// Mnemonics and register names (a, x, y, sp, xl, xh, yl, yh, cc) are case-insensitive; labels are
// case-sensitive. Numbers are decimal, `$`/`0x` hexadecimal, `%`/`0b` binary or a 'c' character.
// An address made only of numbers that fits in a byte uses the short (1-byte) form where one
// exists; one that names a symbol always uses the long (2-byte) form, so sizes never depend on
// symbol values. Pointers default to `.w`; `.e` (24-bit target) is only for LDF/CALLF/JPF.
// JRxx/CALLR/BTJT/BTJF targets must be in the same file and within -128..127 bytes.
//
// Directives: `org` (once, before any code), `db`, `dw` (high byte first), `label: ram N`
// (reserves N bytes of RAM), `__line N` (debug map) and `__asmline N` (maps the following lines
// to C source line N, N+1, ... for error messages; `__asmline 0` ends it).
//
// --format=raw resolves every symbol within this one file, places RAM from kSTM8RamBase and
// rejects code past kSTM8FlashEnd or RAM past kSTM8RamDataLimit. Throws std::runtime_error on any
// assembly error.
std::string assembleSTM8(const std::string &asmText);

// Separate-compilation entry point: an undefined symbol becomes a relocation against its name,
// and a same-file code/RAM address one against ".."/"..d". 8-bit fields and relative branches
// can't hold a relocatable address.
ObjectFile assembleSTM8Object(const std::string &asmText);

std::string assembleSTM8DebugMap(const std::string &asmText, const std::string &sourcePath,
                                 const std::vector<std::pair<std::string, bool>> &symbols,
                                 bool allowExternal = false);

// Link-time patcher for kSTM8RelocAbs24.
void patchSTM8Abs24(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr);

}  // namespace rcc
