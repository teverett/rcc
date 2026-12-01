#include "M16cLinkerFactory.h"

#include <sstream>
#include <stdexcept>
#include <string>

#include "codegen/m16c/M16cAssembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {
// 0xE000 must match M16cCodegen.cpp's kInitialSp.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    ldc 0xE000,sp\n"
    "    jsr.a fn_main\n"
    "halt:\n"
    "    jmp halt\n";

uint32_t getLE(const std::vector<uint8_t> &image, uint32_t at, int bytes) {
    uint32_t v = 0;
    for (int i = 0; i < bytes; i++) v |= static_cast<uint32_t>(image.at(at + i)) << (8 * i);
    return v;
}

void putLE(std::vector<uint8_t> &image, uint32_t at, int bytes, uint32_t v) {
    for (int i = 0; i < bytes; i++) image.at(at + i) = static_cast<uint8_t>((v >> (8 * i)) & 0xFF);
}

// *site += value, refusing a result that no longer fits the field instead of truncating it.
void patchChecked(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, int bytes, uint32_t limit,
                  const char *what) {
    uint64_t sum = static_cast<uint64_t>(getLE(image, siteOffset, bytes)) + value;
    if (sum > limit) {
        std::ostringstream msg;
        msg << "m16c link: " << what << " 0x" << std::hex << sum << " doesn't fit its field";
        throw std::runtime_error(msg.str());
    }
    putLE(image, siteOffset, bytes, static_cast<uint32_t>(sum));
}

void patchAbs16(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    patchChecked(image, siteOffset, value, 2, 0xFFFF, "16-bit address");
}

void patchAbs24(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    patchChecked(image, siteOffset, value, 3, 0xFFFFF, "20-bit address");
}
}  // namespace

std::unique_ptr<TargetLinker> makeM16cLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kM16cBaseAddress;
    config.machineType = kM16cCoffMachine;
    config.entryObject = assembleM16cObject(kEntryAsm);
    config.relocPatchers[kM16cRelocAbs16] = patchAbs16;
    config.relocPatchers[kM16cRelocAbs24] = patchAbs24;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
