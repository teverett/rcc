#include "VectrexLinkerFactory.h"

#include <string>

#include "linker/GenericLinker.h"
#include "codegen/m6809/M6809Assembler.h"
#include "codegen/m6809/M6809VectrexEntry.h"

namespace rcc {

namespace {
// $0000: the Vectrex maps the cartridge there, not RAM - unlike kM6809BaseAddress (0x3000),
// which is a CoCo RAM convention.
constexpr uint32_t kVectrexBaseAddress = 0x0000;

// The cartridge header (M6809VectrexEntry.h), then the usual entry sequence and the scratch cells
// every object's code references.
std::string entryAsm() {
    return std::string("org 0\n") + kVectrexHeaderAsm +
           "_start:\n"
           "    lds " + std::to_string(kVectrexStackTop) + "\n"
           "    jsr [fn_main]\n"
           "    std [ac]\n"
           "halt:\n"
           "    jmp [halt]\n"
           "ac: dw 0\n"
           "_bc: dw 0\n"
           "cx: dw 0\n"
           "dx: dw 0\n"
           "ptr: dw 0\n"
           "wa0: dw 0\n"
           "wa1: dw 0\n"
           "wa2: dw 0\n"
           "wa3: dw 0\n"
           "wb0: dw 0\n"
           "wb1: dw 0\n"
           "wb2: dw 0\n"
           "wb3: dw 0\n"
           "wret0: dw 0\n"
           "wret1: dw 0\n"
           "wret2: dw 0\n"
           "wret3: dw 0\n"
           "wacc: dw 0\n";
}
}  // namespace

std::unique_ptr<TargetLinker> makeVectrexLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kVectrexBaseAddress;
    config.machineType = kM6809CoffMachine;
    config.entryObject = assembleM6809Object(entryAsm());
    config.relocPatchers[kM6809RelocAbs16] = RelocKinds::patchAbs16BE;
    config.outputFormats = {"raw", "coff", "elf", "aout", "vectrex"};
    config.addressUnitBytes = 1;
    config.outputUnitBits = 8;
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
