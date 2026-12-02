#include "SordM5LinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/z80/Z80Assembler.h"
#include "linker/factory/Z80LinkerFactory.h"

#include <string>

namespace rcc {

namespace {
// $2000: the Sord M5's own fixed cartridge ROM window (see sordm5.h's own header comment) -
// the monitor ROM jumps straight here on reset, no header/signature to write first.
//
// $8000: one past the top of the M5's own 4K internal RAM ($7000-$7FFF) - the only writable
// memory a plain cartridge has, so SP has to land inside it, unlike plain `z80`'s own entry stub
// where $FF00 is itself ordinary RAM.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    ld sp, 32768\n"
    "    call fn_main\n"
    "    ld hl, [ac]\n"
    "halt:\n"
    "    jp halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeSordM5Linker() {
    GenericLinkerConfig config;
    config.baseAddress = 0x2000;
    config.machineType = kZ80CoffMachine;
    config.entryObject = assembleZ80Object(std::string(kEntryAsm) + kZ80SharedCellsAsm);
    config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
