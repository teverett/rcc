#include "I8008LinkerFactory.h"

#include <string>

#include "linker/GenericLinker.h"
#include "codegen/i8008/I8008Assembler.h"

namespace rcc {

namespace {
// Initializes the same three RAM cells as I8008Codegen.cpp's whole-program `_start` (the subexpression stack
// pointer `sp`, the frame-pointer chain `fpsp` and the frame allocator `fnext`), then calls `main`.
std::string entryAsm() {
    std::string text = "org 0\n";
    std::string init;
    auto cell = [&](const char *name, uint32_t address, uint32_t value) {
        std::string a = std::to_string(address), v = std::to_string(value);
        text += std::string(name) + " = " + a + "\n";
        init += "    mvihi h, " + std::string(name) + "\n    mvilo l, " + name + "\n    mvilo a, " + v +
                "\n    mov m, a\n";
        init += "    mvihi h, " + std::string(name) + "+1\n    mvilo l, " + name + "+1\n    mvihi a, " + v +
                "\n    mov m, a\n";
    };
    cell("sp", kI8008PseudoBase + 10, kI8008StackBase);
    cell("fpsp", kI8008PseudoBase + 16, kI8008FpStackBase);
    cell("fnext", kI8008PseudoBase + 14, kI8008FrameBase);
    return text + "_start:\n" + init + "    cal fn_main\nhalt:\n    jmp halt\n";
}

// These two patch a `mvihi r, X` / `mvilo r2, X` pair: I8008Assembler.cpp only accepts a relocated
// mvihi directly followed by its mvilo, so the Hi site's offset is always exactly 2 less than its
// Lo partner's, and Hi is patched before Lo, so the carry out of the (still unpatched) low-byte
// addition can be computed by reading the Lo site directly.
void patchAbs16Lo(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    image[siteOffset] = static_cast<uint8_t>(image[siteOffset] + (value & 0xFF));
}
void patchAbs16Hi(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint32_t loByte = image[siteOffset + 2];
    uint32_t carry = (loByte + (value & 0xFF)) > 0xFF ? 1 : 0;
    image[siteOffset] = static_cast<uint8_t>(image[siteOffset] + ((value >> 8) & 0xFF) + carry);
}
}  // namespace

std::unique_ptr<TargetLinker> makeI8008Linker() {
    GenericLinkerConfig config;
    config.baseAddress = kI8008BaseAddress;
    config.machineType = kI8008CoffMachine;
    config.entryObject = assembleI8008Object(entryAsm());
    config.relocPatchers[kI8008RelocAbs16] = RelocKinds::patchAbs16;
    config.relocPatchers[kI8008RelocAbs16Lo] = patchAbs16Lo;
    config.relocPatchers[kI8008RelocAbs16Hi] = patchAbs16Hi;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
