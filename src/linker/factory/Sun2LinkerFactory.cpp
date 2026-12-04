#include "Sun2LinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/m68k/M68kAssembler.h"

namespace rcc {

namespace {
// No reset-vector table: see M68kCodegen.cpp's own Sun2 entry-sequence comment for why. The
// PROM monitor's `g` command enters this with a JSR, leaving every data/address register
// undefined, so SP is set explicitly; `main`'s result sits in D0 and control returns to the
// monitor with RTS rather than looping forever.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    move.l #1048576,sp\n"
    "    jsr fn_main\n"
    "    rts\n";
}  // namespace

std::unique_ptr<TargetLinker> makeSun2Linker() {
    GenericLinkerConfig config;
    config.baseAddress = kSun2BaseAddress;
    config.machineType = kM68kCoffMachine;
    config.entryObject = assembleM68kObject(kEntryAsm, M68kCpu::M68010);
    config.relocPatchers[kM68kRelocAbs32] = RelocKinds::patchAbs32BE;
    config.outputFormats = {"raw"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
