#include "Pdp10LinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/pdp10/Pdp10Assembler.h"
#include "codegen/pdp10/Pdp10Codegen.h"

namespace rcc {

namespace {

constexpr uint64_t kMask18 = 0777777;
constexpr uint64_t kMask36 = 0777777777777ULL;

// Reads/writes one 36-bit word packed as 5 big-endian bytes (top 4 bits of the first byte
// unused/zero) - the same layout Pdp10Assembler.cpp's own emit36() produces (see Pdp10Codegen.h's
// header comment).
uint64_t read36(const std::vector<uint8_t> &image, uint32_t siteOffset) {
    return (static_cast<uint64_t>(image[siteOffset] & 0xF) << 32) | (static_cast<uint64_t>(image[siteOffset + 1]) << 24) |
           (static_cast<uint64_t>(image[siteOffset + 2]) << 16) | (static_cast<uint64_t>(image[siteOffset + 3]) << 8) |
           static_cast<uint64_t>(image[siteOffset + 4]);
}
void write36(std::vector<uint8_t> &image, uint32_t siteOffset, uint64_t word) {
    word &= kMask36;
    image[siteOffset] = static_cast<uint8_t>((word >> 32) & 0xF);
    image[siteOffset + 1] = static_cast<uint8_t>((word >> 24) & 0xFF);
    image[siteOffset + 2] = static_cast<uint8_t>((word >> 16) & 0xFF);
    image[siteOffset + 3] = static_cast<uint8_t>((word >> 8) & 0xFF);
    image[siteOffset + 4] = static_cast<uint8_t>(word & 0xFF);
}

// Every relocated reference is an address in a word's low 18 bits (see Pdp10Assembler.h). That
// field isn't byte-aligned in the 5-byte packing, so `siteOffset` is the word's own start. The
// field already holds the addend (a same-object target's pre-link word offset, or the constant
// added to an external symbol), so the resolved value is added to it, modulo 2^18.
void patchAbs18(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint64_t word = read36(image, siteOffset);
    uint64_t field = (word + value) & kMask18;
    write36(image, siteOffset, (word & ~kMask18) | field);
}

// 32768 decimal (0100000 octal) must match Pdp10Codegen.cpp's own private kInitialSp. `15` is
// AC17's decimal register number (P) - see Pdp10Codegen.h's own header comment.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    movei 15,32768\n"
    "    pushj 15,fn_main\n"
    "halt:\n"
    "    halt\n"
    "    jrst 0,halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makePdp10Linker() {
    GenericLinkerConfig config;
    config.baseAddress = kPdp10BaseAddress * 5;  // in packed bytes, like pdp7's word address * 3
    config.machineType = kPdp10CoffMachine;
    config.entryObject = assemblePdp10Object(kEntryAsm);
    config.relocPatchers[kPdp10RelocAbs18] = patchAbs18;
    // For --gc-sections: a ".." site's field is its same-object target's pre-link word offset;
    // GenericLinker's section math is in packed bytes.
    config.addrFieldExtractors[kPdp10RelocAbs18] = [](const std::vector<uint8_t> &image, uint32_t siteOffset) {
        return static_cast<uint32_t>(read36(image, siteOffset) & kMask18) * 5;
    };
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    config.addressUnitBytes = 5;
    config.outputUnitBits = 36;
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
