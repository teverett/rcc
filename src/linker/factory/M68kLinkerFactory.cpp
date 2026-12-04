#include "M68kLinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/m68k/M68kAssembler.h"

namespace rcc {

namespace {
// 0x100000 must match M68kCodegen.cpp's private kInitialSP.
// `dc.l _start` lets the assembler relocate reset vector 1 itself.
constexpr const char *kEntryAsm =
    "org 0\n"
    "    dc.l 1048576\n"
    "    dc.l _start\n"
    "_start:\n"
    "    move.l #1048576,sp\n"
    "    jsr fn_main\n"
    "halt:\n"
    "    bra halt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeM68kLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kM68kBaseAddress;
    config.machineType = kM68kCoffMachine;
    config.entryObject = assembleM68kObject(kEntryAsm);
    config.relocPatchers[kM68kRelocAbs32] = RelocKinds::patchAbs32BE;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
