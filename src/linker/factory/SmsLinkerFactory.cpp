#include "SmsLinkerFactory.h"

#include "codegen/z80/Z80SegaEntry.h"
#include "linker/factory/Z80CartridgeLinker.h"

namespace rcc {

std::unique_ptr<TargetLinker> makeSmsLinker() {
    Z80CartridgeLayout layout;
    layout.machineName = "Master System";
    layout.baseAddress = 0;
    layout.ramBase = kSegaRamBase;
    layout.ramDataLimit = kSegaRamDataLimit;
    layout.entryAsm = [](const std::string &initCalls) {
        return z80SegaEntryAsm(initCalls, /*pauseCounter=*/true);
    };
    layout.outputFormats = {"raw", "coff", "elf", "aout", "sms"};
    return makeZ80CartridgeLinker(std::move(layout));
}

}  // namespace rcc
