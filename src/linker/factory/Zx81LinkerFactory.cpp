#include "Zx81LinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/z80/Z80Assembler.h"
#include "linker/factory/Z80LinkerFactory.h"

#include <string>

namespace rcc {

namespace {
// 16443 is CDFLAG ($403B); 3875 and 3883 are the ROM's FAST ($0F23) and SLOW ($0F2B) command
// routines.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    ld a, [16443]\n"
    "    push af\n"
    "    call 3875\n"
    "    call fn_main\n"
    "    pop af\n"
    "    bit 6, a\n"
    "    jp z, zx81_return\n"
    "    call 3883\n"
    "zx81_return:\n"
    "    ld hl, [ac]\n"
    "    ld b, h\n"
    "    ld c, l\n"
    "    ret\n";
}  // namespace

std::unique_ptr<TargetLinker> makeZx81Linker(uint32_t baseAddress) {
    GenericLinkerConfig config;
    config.baseAddress = baseAddress;
    config.machineType = kZ80CoffMachine;
    config.entryObject = assembleZ80Object(std::string(kEntryAsm) + kZ80SharedCellsAsm);
    config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
