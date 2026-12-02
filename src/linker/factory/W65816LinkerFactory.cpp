#include "W65816LinkerFactory.h"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "codegen/w65816/W65816Assembler.h"
#include "codegen/w65816/W65816Codegen.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

// Every linked object's globals (see W65816Assembler.h's own `rambase`/`ram` comment) are placed
// starting right after the fixed pseudo-register equates (W65816Codegen.cpp's generate() emits
// the identical ones as plain equates, needing no linker involvement at all - see that file's
// own comment on why they can't be `ram` reservations), in bank 0's own low page, $0000-$1FFF -
// LoROM's fixed hardware mirror of the console's real WRAM (see W65816Codegen.h's "SINGLE BANK
// ONLY" comment).
constexpr uint32_t kGlobalsWramBase = kW65816PseudoRegisterBytes;
// S's initial value and the software call-frame stack's initial top - both explained in
// W65816Codegen.cpp's own comment on kFrameStackTop/kHardwareStackTop (which these must match).
constexpr uint32_t kHardwareStackTop = 0x01FF;
constexpr uint32_t kFrameStackTop = 0x1FFE;
// How much of the 8KB WRAM mirror ($0000-$1FFF) must stay free, below the highest WRAM address
// any `ram` reservation reaches, for the software call-frame stack (which starts at
// kFrameStackTop and grows down) and the real hardware stack (page 1, which that same mirror
// also covers) to have room to work in. Conservative, not exact: this backend has no stack-depth
// analysis, so - like every other fixed-stack-budget 6502-family target here - a sufficiently
// deep call chain or large local array can still overrun it (see docs/known-bugs.md).
constexpr uint32_t kStackHeadroom = 0x1A00;  // 6.5KB of headroom below kFrameStackTop

std::string entryAsm(const std::string &ramInitCalls) {
    std::ostringstream out;
    out << "org 0\n"
           "ptr = 0\n"
           "ac = 2\n"
           "bc = 4\n"
           "cx = 6\n"
           "dx = 8\n"
           "sp = 10\n"
           "fp = 12\n"
           "wac = 14\n"
           "wbc = 22\n"
           "wtmp = 30\n"
           "wtmp2 = 38\n"
           "_start:\n"
           "    clc\n"
           "    xce\n"
           "    ldai "
        << kHardwareStackTop
        << "\n"
           "    tcs\n"
           "    rep 0x30\n"
           "    ldai "
        << kFrameStackTop
        << "\n"
           "    sta sp\n"
           "    stz fp\n"
        << ramInitCalls
        << "    jsr fn_main\n"
           "    lda ac\n"
           "halt:\n"
           "    jmp halt\n";
    return out.str();
}

class W65816Linker : public TargetLinker {
   public:
    explicit W65816Linker(uint32_t baseAddress) : baseAddress_(baseAddress) {}

    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::vector<ObjectFile> objs = objects;
        std::string ramInitCalls;
        const std::string ramInitLabel = w65816RamInitLabel();
        for (size_t i = 0; i < objs.size(); i++) {
            std::string renamed = ramInitLabel + "_" + std::to_string(i);
            bool defines = false;
            for (auto &sym : objs[i].symbols) {
                if (sym.name != ramInitLabel) continue;
                sym.name = renamed;
                defines = defines || sym.isDefined;
            }
            for (auto &rel : objs[i].relocations) {
                if (rel.symbolName == ramInitLabel) rel.symbolName = renamed;
            }
            if (defines) ramInitCalls += "    jsr " + renamed + "\n";
        }

        GenericLinkerConfig config;
        config.baseAddress = baseAddress_;
        config.machineType = kW65816CoffMachine;
        config.dataBaseAddress = kGlobalsWramBase;
        config.entryObject = assembleW65816Object(entryAsm(ramInitCalls));
        config.relocPatchers[kW65816RelocAbs16] = RelocKinds::patchAbs16;
        config.outputFormats = {"raw", "coff", "elf", "aout", "snesrom"};

        uint32_t ramUsed = 0;
        for (const auto &obj : objs) ramUsed += obj.dataSize;
        if (kGlobalsWramBase + ramUsed > kStackHeadroom) {
            throw std::runtime_error(
                "w65816 linker: the objects' globals need " + std::to_string(ramUsed) +
                " bytes of WRAM, more than the " + std::to_string(kStackHeadroom - kGlobalsWramBase) +
                " bytes left below the call-frame and hardware stacks in the 8KB WRAM mirror "
                "($0000-$1FFF) - see W65816LinkerFactory.cpp's own kStackHeadroom");
        }
        return GenericLinker(std::move(config)).merge(objs, gcSections);
    }

    std::vector<std::string> outputFormats() const override { return {"raw", "coff", "elf", "aout", "snesrom"}; }

   private:
    uint32_t baseAddress_;
};

}  // namespace

std::unique_ptr<TargetLinker> makeW65816Linker(uint32_t baseAddress) {
    return std::make_unique<W65816Linker>(baseAddress);
}

}  // namespace rcc
