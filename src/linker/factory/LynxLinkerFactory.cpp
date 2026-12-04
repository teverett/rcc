#include "LynxLinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/z80/Z80Assembler.h"
#include "linker/factory/Z80LinkerFactory.h"

#include <string>

namespace rcc {

namespace {
// $6000: confirmed read/write RAM at the Camputers Lynx's own power-on-reset state (see
// LynxLinkerFactory.h's own header comment).
//
// $E000: one past the top of that confirmed 32K window ($6000-$DFFF).
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    ld sp, 57344\n"
    "    call fn_main\n"
    "    ld hl, [ac]\n"
    "halt:\n"
    "    jp halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeLynxLinker() {
    GenericLinkerConfig config;
    config.baseAddress = 0x6000;
    config.machineType = kZ80CoffMachine;
    config.entryObject = assembleZ80Object(std::string(kEntryAsm) + kZ80SharedCellsAsm);
    config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
