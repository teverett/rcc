#include "MCS51LinkerFactory.h"

#include <string>
#include <utility>
#include <vector>

#include "codegen/mcs51/MCS51Assembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

const std::vector<std::string> kOutputFormats = {"raw", "coff", "elf", "aout"};

// Must match MCS51Codegen.cpp's whole-program `_start` sequence.
std::string entryAsm(const std::string &initCalls) {
    return std::string("org 0\n") + kMCS51PseudoRegisterEquates + "\n_start:\n    mov sp, #" +
           std::to_string(kMCS51StackPointerInit) + "\n    mov dptr, #" + kMCS51FrameStackLabel +
           "\n    mov _ssp, dpl\n    mov _ssp+1, dph\n" + initCalls +
           "    lcall fn_main\n    mov a, _ac\nhalt:\n    ljmp halt\n" + kMCS51FrameStackLabel + ": xdata " +
           std::to_string(kMCS51FrameStackBytes) + "\n";
}

class MCS51Linker : public TargetLinker {
   public:
    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::vector<ObjectFile> objs = objects;
        std::string initCalls;
        for (size_t i = 0; i < objs.size(); i++) {
            std::string renamed = std::string(kMCS51InitLabel) + "_" + std::to_string(i);
            bool defines = false;
            for (auto &sym : objs[i].symbols) {
                if (sym.name != kMCS51InitLabel) continue;
                sym.name = renamed;
                defines = defines || sym.isDefined;
            }
            for (auto &rel : objs[i].relocations) {
                if (rel.symbolName == kMCS51InitLabel) rel.symbolName = renamed;
            }
            if (defines) initCalls += "    lcall " + renamed + "\n";
        }
        GenericLinkerConfig config;
        config.baseAddress = kMCS51BaseAddress;
        config.machineType = kMCS51CoffMachine;
        config.entryObject = assembleMCS51Object(entryAsm(initCalls));
        config.relocPatchers[kMCS51RelocAbs16] = RelocKinds::patchAbs16BE;
        config.relocPatchers[kMCS51RelocAddr11] = patchMCS51Addr11;
        config.outputFormats = kOutputFormats;
        // XDATA and CODE both start at address 0 but are separate, non-aliasing address spaces
        // reached over separate buses (MOVX vs. PC-fetch).
        config.dataBaseAddress = 0;
        return GenericLinker(std::move(config)).merge(objs, gcSections);
    }

    std::vector<std::string> outputFormats() const override { return kOutputFormats; }
};

}  // namespace

std::unique_ptr<TargetLinker> makeMCS51Linker() { return std::make_unique<MCS51Linker>(); }

}  // namespace rcc
