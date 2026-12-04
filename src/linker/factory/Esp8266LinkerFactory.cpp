#include "Esp8266LinkerFactory.h"

#include "codegen/esp8266/Esp8266Assembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

uint32_t get24LE(const std::vector<uint8_t> &image, size_t idx) {
    return static_cast<uint32_t>(image[idx]) | (static_cast<uint32_t>(image[idx + 1]) << 8) |
           (static_cast<uint32_t>(image[idx + 2]) << 16);
}
void put24LE(std::vector<uint8_t> &image, size_t idx, uint32_t v) {
    image[idx] = static_cast<uint8_t>(v & 0xFF);
    image[idx + 1] = static_cast<uint8_t>((v >> 8) & 0xFF);
    image[idx + 2] = static_cast<uint8_t>((v >> 16) & 0xFF);
}

// `call0`'s 18-bit, 4-aligned PC-relative field (bits 6-23 of its 3-byte word; bits 0-5 are
// always the fixed `0x05` op0/n discriminator - see Esp8266Assembler.h).
void patchEsp8266Call0(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    uint32_t word = get24LE(image, siteOffset);
    uint32_t pcAligned = siteFinalAddr & ~3u;
    int32_t delta = static_cast<int32_t>(value) - static_cast<int32_t>(pcAligned + 4);
    uint32_t word4 = static_cast<uint32_t>(delta >> 2) & 0x3FFFFu;
    word = (word & 0x3Fu) | (word4 << 6);
    put24LE(image, siteOffset, word);
}

// Zeroes all of DRAM (see Esp8266Codegen.h's own header comment on why no initializer-copy step
// runs here under separate compilation yet) and calls `fn_main`.
constexpr const char *kEntryAsm =
    "org 0\n"
    // `raw`'s own whole-program convention enters at the image's first byte - a jump over the
    // literal pool keeps that true despite `l32r`'s own backward-only literal placement (see
    // Esp8266Assembler.h); GenericLinker always places the entry object first, so this is the
    // whole linked program's own byte 0.
    "    j past_pool\n"
    "align 4\n"
    "LIT_SP: dw 0x3FFFC000\n"
    "LIT_DRAMBASE: dw 0x3FFE8000\n"
    "LIT_DRAMSIZE: dw 0x14000\n"
    "align 4\n"
    "past_pool:\n"
    "align 4\n"
    "_start:\n"
    "    l32r a1,LIT_SP\n"
    "    l32r a2,LIT_DRAMBASE\n"
    "    l32r a3,LIT_DRAMSIZE\n"
    "    movi a4,0\n"
    "zloop:\n"
    "    beqz a3,zdone\n"
    "    s8i a4,a2,0\n"
    "    addi a2,a2,1\n"
    "    addi a3,a3,-1\n"
    "    j zloop\n"
    "zdone:\n"
    "    call0 fn_main\n"
    "halt:\n"
    "    j halt\n";

}  // namespace

std::unique_ptr<TargetLinker> makeEsp8266Linker() {
    GenericLinkerConfig config;
    config.baseAddress = kEsp8266IRamBase;
    config.machineType = kEsp8266CoffMachine;
    config.entryObject = assembleEsp8266Object(kEntryAsm);
    config.relocPatchers[kEsp8266RelocAbs32Flash] = RelocKinds::patchAbs32;
    config.relocPatchers[kEsp8266RelocAbs32Ram] = RelocKinds::patchAbs32;
    config.relocPatchers[kEsp8266RelocCall0] = patchEsp8266Call0;
    config.dataBaseAddress = kEsp8266DRamBase;
    config.outputFormats = {"raw", "esp8266img", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
