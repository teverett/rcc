#include "AmigaLinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/m68k/M68kAssembler.h"

namespace rcc {

namespace {
// No reset vector table and no stack setup: AmigaDOS's own RunCommand allocates this process
// its own stack and enters the program's first hunk with a JSR, leaving A7 already valid (see
// M68kCodegen.cpp's own Amiga entry-sequence comment, which this mirrors exactly). `main`'s
// result sits in D0 and becomes this program's DOS return code on RTS.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    jsr fn_main\n"
    "    rts\n";
}  // namespace

std::unique_ptr<TargetLinker> makeAmigaLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kM68kBaseAddress;
    config.machineType = kM68kCoffMachine;
    config.entryObject = assembleM68kObject(kEntryAsm);
    config.relocPatchers[kM68kRelocAbs32] = RelocKinds::patchAbs32BE;
    // The single CODE hunk this links to is loaded at whatever address AmigaOS's own LoadSeg
    // picks, not at this link's `baseAddress` (0) - every absolute reference merge() patches
    // in needs a real HUNK_RELOC32 record so the OS can correct it once it knows that address
    // (see ObjectFile::relocatedOffsets' own comment, and AmigaHunkFormat.cpp's writer).
    config.positionIndependentRelocTypes = {kM68kRelocAbs32};
    config.outputFormats = {"hunk"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
