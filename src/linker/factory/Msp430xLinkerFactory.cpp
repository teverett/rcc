#include "Msp430xLinkerFactory.h"

#include "codegen/msp430x/Msp430xAssembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {
// Symbolic-mode (As=01, PC source/destination register) extra word: the word holds the
// constant addend, and becomes the displacement from the PC after the word is fetched
// (siteFinalAddr + 2) to symbol + addend.
void patchPcRel16(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    int32_t addend = static_cast<int16_t>(image[siteOffset] | (image[siteOffset + 1] << 8));
    int32_t rel = static_cast<int32_t>(value) + addend - static_cast<int32_t>(siteFinalAddr + 2);
    image[siteOffset] = static_cast<uint8_t>(rel & 0xFF);
    image[siteOffset + 1] = static_cast<uint8_t>((rel >> 8) & 0xFF);
}

// 0xE000 must match Msp430xCodegen.cpp's private kInitialSp.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    mov #57344,sp\n"
    "    call #fn_main\n"
    "halt:\n"
    "    jmp halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeMsp430xLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kMsp430xBaseAddress;
    config.machineType = kMsp430xCoffMachine;
    config.entryObject = assembleMsp430xObject(kEntryAsm);
    config.relocPatchers[kMsp430xRelocAbs16] = RelocKinds::patchAbs16;
    config.relocPatchers[kMsp430xRelocRel16] = patchPcRel16;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
