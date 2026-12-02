#include "MtxLinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/z80/Z80Assembler.h"
#include "linker/factory/Z80LinkerFactory.h"

#include <string>

namespace rcc {

namespace {
// $4000: the start of RAM on every documented MTX configuration - see MtxLinkerFactory.h's own
// header comment.
//
// $C000: one past the top of the smallest documented RAM config (the MTX500's 32KB, $4000-
// $BFFF), so this stack pointer is safe on an MTX512 or RS128 too.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    ld sp, 49152\n"
    "    call fn_main\n"
    "    ld hl, [ac]\n"
    "halt:\n"
    "    jp halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeMtxLinker() {
    GenericLinkerConfig config;
    config.baseAddress = 0x4000;
    config.machineType = kZ80CoffMachine;
    config.entryObject = assembleZ80Object(std::string(kEntryAsm) + kZ80SharedCellsAsm);
    config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
