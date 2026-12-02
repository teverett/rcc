#include "MsxLinkerFactory.h"

#include <string>

#include "codegen/z80/Z80Assembler.h"
#include "codegen/z80/Z80MsxEntry.h"
#include "linker/GenericLinker.h"
#include "linker/factory/Z80CartridgeLinker.h"
#include "linker/factory/Z80LinkerFactory.h"

namespace rcc {

std::unique_ptr<TargetLinker> makeMsxLinker() {
    Z80CartridgeLayout layout;
    layout.machineName = "MSX";
    layout.baseAddress = kMsxCartridgeBase;
    layout.ramBase = kMsxRamBase;
    layout.ramDataLimit = kMsxRamDataLimit;
    layout.entryAsm = z80MsxEntryAsm;
    layout.outputFormats = {"raw", "coff", "elf", "aout", "msxrom"};
    return makeZ80CartridgeLinker(std::move(layout));
}

std::unique_ptr<TargetLinker> makeMsx2Linker() {
    std::string entryAsm = "org 0\n" + z80MsxHeaderAsm() +
                           "_start:\n"
                           "    ld sp, " + std::to_string(kMsxStackTop) + "\n"
                           "    call fn_main\n"
                           "    ld hl, [ac]\n"
                           "halt:\n"
                           "    jp halt\n";
    GenericLinkerConfig config;
    config.baseAddress = kMsxCartridgeBase;
    config.machineType = kZ80CoffMachine;
    config.entryObject = assembleZ80Object(entryAsm + kZ80SharedCellsAsm);
    config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
    config.outputFormats = {"raw", "coff", "elf", "aout", "msxrom"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
