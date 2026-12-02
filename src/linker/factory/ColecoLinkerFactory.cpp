#include "ColecoLinkerFactory.h"

#include "codegen/z80/Z80Assembler.h"
#include "codegen/z80/Z80ColecoEntry.h"
#include "linker/factory/Z80CartridgeLinker.h"

namespace rcc {

std::unique_ptr<TargetLinker> makeColecoLinker() {
    Z80CartridgeLayout layout;
    layout.machineName = "ColecoVision";
    layout.baseAddress = kZ80BaseAddress;
    layout.ramBase = kColecoRamBase;
    layout.ramDataLimit = kColecoRamDataLimit;
    layout.entryAsm = z80ColecoEntryAsm;
    layout.outputFormats = {"raw", "coff", "elf", "aout", "colecorom"};
    return makeZ80CartridgeLinker(std::move(layout));
}

}  // namespace rcc
