#include "Z80LinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/z80/Z80Assembler.h"

#include <string>

namespace rcc {

const char *const kZ80SharedCellsAsm =
    "ac: db 0, 0\n"
    "_bc: db 0, 0\n"
    "cx: db 0, 0\n"
    "dx: db 0, 0\n"
    "ptr: db 0, 0\n"
    "wa0: db 0, 0\n"
    "wa1: db 0, 0\n"
    "wa2: db 0, 0\n"
    "wa3: db 0, 0\n"
    "wb0: db 0, 0\n"
    "wb1: db 0, 0\n"
    "wb2: db 0, 0\n"
    "wb3: db 0, 0\n"
    "wr0: db 0, 0\n"
    "wr1: db 0, 0\n"
    "wr2: db 0, 0\n"
    "wr3: db 0, 0\n"
    "wret0: db 0, 0\n"
    "wret1: db 0, 0\n"
    "wret2: db 0, 0\n"
    "wret3: db 0, 0\n"
    "wacc: db 0, 0\n";

namespace {
// 65280 (0xFF00): the Z80's SP is undefined at reset, and CALL/RET/PUSH/POP need a real value.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    ld sp, 65280\n"
    "    call fn_main\n"
    "    ld hl, [ac]\n"
    "halt:\n"
    "    jp halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeZ80Linker(uint32_t baseAddress) {
    GenericLinkerConfig config;
    config.baseAddress = baseAddress;
    config.machineType = kZ80CoffMachine;
    config.entryObject = assembleZ80Object(std::string(kEntryAsm) + kZ80SharedCellsAsm);
    config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
    config.outputFormats = {"raw", "coff", "elf", "aout", "cmd", "sna", "amsdos", "sms", "gg"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
