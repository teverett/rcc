#include "SM83LinkerFactory.h"

#include <sstream>
#include <stdexcept>
#include <string>

#include "codegen/sm83/SM83GameboyEntry.h"
#include "linker/GenericLinker.h"

namespace rcc {

const char *const kSM83SharedCellsAsm =
    "ac: db 0, 0\n"
    "_bc: db 0, 0\n"
    "cx: db 0, 0\n"
    "dx: db 0, 0\n"
    "ptr: db 0, 0\n"
    "fp: db 0, 0\n"
    "wa0: db 0, 0\n"
    "wa1: db 0, 0\n"
    "wa2: db 0, 0\n"
    "wa3: db 0, 0\n"
    "wb0: db 0, 0\n"
    "wb1: db 0, 0\n"
    "wb2: db 0, 0\n"
    "wb3: db 0, 0\n"
    "wr0: db 0, 0\n"
    "wr1: db 0, 0\n"
    "wr2: db 0, 0\n"
    "wr3: db 0, 0\n"
    "wret0: db 0, 0\n"
    "wret1: db 0, 0\n"
    "wret2: db 0, 0\n"
    "wret3: db 0, 0\n"
    "wacc: db 0, 0\n";

namespace {

std::string sharedCellsInRam() {
    std::istringstream in(kSM83SharedCellsAsm);
    std::ostringstream out;
    std::string line;
    while (std::getline(in, line)) {
        size_t colon = line.find(':');
        if (colon != std::string::npos) out << line.substr(0, colon) << ": ram 2\n";
    }
    return out.str();
}

class GameboyLinker : public TargetLinker {
   public:
    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::vector<ObjectFile> objs = objects;
        std::string initCalls;
        for (size_t i = 0; i < objs.size(); i++) {
            std::string renamed = std::string(kSM83RamInitLabel) + "_" + std::to_string(i);
            bool defines = false;
            for (auto &sym : objs[i].symbols) {
                if (sym.name != kSM83RamInitLabel) continue;
                sym.name = renamed;
                defines = defines || sym.isDefined;
            }
            for (auto &rel : objs[i].relocations) {
                if (rel.symbolName == kSM83RamInitLabel) rel.symbolName = renamed;
            }
            if (defines) initCalls += "    call " + renamed + "\n";
        }

        GenericLinkerConfig config;
        config.baseAddress = kGameboyCartridgeBase;
        config.machineType = kSM83CoffMachine;
        config.dataBaseAddress = kGameboyRamBase;
        config.entryObject = assembleSM83Object("org 0\n" + sm83GameboyEntryAsm(initCalls) + sharedCellsInRam());
        config.relocPatchers[kSM83RelocAbs16] = RelocKinds::patchAbs16;
        config.outputFormats = outputFormats();

        uint32_t ramUsed = config.entryObject.dataSize;
        for (const auto &obj : objs) ramUsed += obj.dataSize;
        if (kGameboyRamBase + ramUsed > kGameboyRamDataLimit) {
            throw std::runtime_error("Game Boy linker: the objects' globals need " + std::to_string(ramUsed) +
                                     " bytes of Work RAM, more than the " +
                                     std::to_string(kGameboyRamDataLimit - kGameboyRamBase) +
                                     " bytes left below the stack");
        }
        return GenericLinker(std::move(config)).merge(objs, gcSections);
    }

    std::vector<std::string> outputFormats() const override { return {"raw", "coff", "elf", "aout", "gbrom"}; }
};

}  // namespace

std::unique_ptr<TargetLinker> makeGameboyLinker() { return std::make_unique<GameboyLinker>(); }

}  // namespace rcc
