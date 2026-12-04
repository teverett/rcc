#include "NS32kLinkerFactory.h"

#include <stdexcept>

#include "codegen/ns32k/NS32kAssembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

void writeDisp32(std::vector<uint8_t> &image, uint32_t siteOffset, int64_t value) {
    std::vector<uint8_t> field = encodeNs32kDisplacement(value, 4);
    for (size_t i = 0; i < field.size(); i++) image[siteOffset + i] = field[i];
}

int64_t readDisp32(const std::vector<uint8_t> &image, uint32_t siteOffset) {
    int length = 0;
    int32_t v = decodeNs32kDisplacement(image, siteOffset, &length);
    if (length != 4) throw std::runtime_error("NS32000 relocation site doesn't hold a 4-byte displacement");
    return v;
}

// An absolute address in a 4-byte displacement: the field holds the addend.
void patchDisp32(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    (void)siteFinalAddr;
    writeDisp32(image, siteOffset, readDisp32(image, siteOffset) + static_cast<int64_t>(value));
}

// A PC-relative 4-byte displacement: the field holds the addend plus its own offset from the
// instruction's first byte, so subtracting the field's final address leaves the distance from
// the instruction.
void patchPcDisp32(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    writeDisp32(image, siteOffset,
                readDisp32(image, siteOffset) + static_cast<int64_t>(value) - static_cast<int64_t>(siteFinalAddr));
}

// 1048576 is kInitialSP (0x00100000), the stack top NS32kCodegen.cpp's whole-program entry uses.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    lprd sp, $1048576\n"
    "    jsr @fn_main\n"
    "done:\n"
    "    wait\n"
    "    br done\n";

}  // namespace

std::unique_ptr<TargetLinker> makeNS32kLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kNs32kBaseAddress;
    config.machineType = kNs32kCoffMachine;
    config.entryObject = assembleNs32kObject(kEntryAsm);
    config.relocPatchers[kNs32kRelocAbs32] = RelocKinds::patchAbs32;
    config.relocPatchers[kNs32kRelocImm32] = RelocKinds::patchAbs32BE;
    config.relocPatchers[kNs32kRelocDisp32] = patchDisp32;
    config.relocPatchers[kNs32kRelocPcDisp32] = patchPcDisp32;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
