#include "VaxLinkerFactory.h"

#include "codegen/vax/VaxAssembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

// A longword PC-relative displacement: the field holds the constant addend, and becomes the
// displacement from the PC just past the field (siteFinalAddr + 4) to symbol + addend.
void patchPcRel32(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    uint32_t addend = static_cast<uint32_t>(image[siteOffset]) | static_cast<uint32_t>(image[siteOffset + 1]) << 8 |
                      static_cast<uint32_t>(image[siteOffset + 2]) << 16 | static_cast<uint32_t>(image[siteOffset + 3]) << 24;
    uint32_t rel = value + addend - (siteFinalAddr + 4);
    for (int i = 0; i < 4; i++) image[siteOffset + static_cast<uint32_t>(i)] = static_cast<uint8_t>(rel >> (8 * i));
}

// 1048576 is kInitialSP (0x00100000), the same stack top VaxCodegen.cpp's whole-program entry uses.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    movl #1048576,sp\n"
    "    calls #0,@#fn_main\n"
    "done:\n"
    "    halt\n"
    "    brb done\n";

}  // namespace

std::unique_ptr<TargetLinker> makeVaxLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kVaxBaseAddress;
    config.machineType = kVaxCoffMachine;
    config.entryObject = assembleVaxObject(kEntryAsm);
    config.relocPatchers[kVaxRelocAbs32] = RelocKinds::patchAbs32;
    config.relocPatchers[kVaxRelocRel32] = patchPcRel32;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
