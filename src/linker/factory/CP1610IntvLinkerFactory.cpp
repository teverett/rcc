#include "CP1610IntvLinkerFactory.h"

#include "linker/GenericLinker.h"
#include "codegen/cp1610/CP1610Assembler.h"

namespace rcc {

namespace {
// $5000: the conventional unexpanded-Intellivision cartridge ROM base - confirmed against
// MAME's own `src/devices/bus/intv/slot.cpp` cartridge loader, which falls back to loading a
// headerless .bin exactly there (see IntvBinFormat.h's own header comment).
constexpr uint32_t kCP1610IntvBaseAddress = 0x5000;

// R6 (the hardware stack pointer) starts at 752 decimal ($02F0): the first System RAM word
// past BACKTAB ($0200-$02EF, the 20x12 background card table - see src/rt/intv/intv.h). The
// CP1610 stack grows upward (PSHR writes then increments R6), so the stack has $02F0-$035F,
// the 112 words left at the top of the 16-bit System RAM ($0200-$035F per the Intellivision
// memory map). Scratchpad RAM ($0100-$01EF) is only 8 bits wide, so the stack never uses it.
// CP1610Assembler.h's dialect takes decimal operands only, the same convention
// CP1610LinkerFactory.cpp's kEntryAsm uses.
constexpr const char *kEntryAsm =
    "org 0\n"
    "_start:\n"
    "    mvii 752,r6\n"
    "    jsr r5,fn_main\n"
    "halt:\n"
    "    hlt\n";
}  // namespace

std::unique_ptr<TargetLinker> makeCP1610IntvLinker() {
    GenericLinkerConfig config;
    config.baseAddress = kCP1610IntvBaseAddress * 2;
    config.machineType = kCP1610CoffMachine;
    config.entryObject = assembleCP1610Object(kEntryAsm);
    config.relocPatchers[kCP1610RelocAbs16] = RelocKinds::patchAbs16;
    config.relocPatchers[kCP1610RelocJump] = patchCP1610Jump;
    config.addressUnitBytes = 2;
    config.outputUnitBits = 16;
    config.outputFormats = {"raw", "coff", "elf", "aout", "intvbin"};
    return std::make_unique<GenericLinker>(std::move(config));
}

}  // namespace rcc
