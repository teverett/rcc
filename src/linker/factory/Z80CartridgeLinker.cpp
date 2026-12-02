#include "Z80CartridgeLinker.h"

#include <sstream>
#include <stdexcept>
#include <utility>

#include "codegen/z80/Z80Assembler.h"
#include "codegen/z80/Z80ColecoEntry.h"
#include "linker/GenericLinker.h"
#include "linker/factory/Z80LinkerFactory.h"

namespace rcc {

namespace {

std::string sharedCellsInRam() {
    std::istringstream in(kZ80SharedCellsAsm);
    std::ostringstream out;
    std::string line;
    while (std::getline(in, line)) {
        size_t colon = line.find(':');
        if (colon != std::string::npos) out << line.substr(0, colon) << ": ram 2\n";
    }
    return out.str();
}

class Z80CartridgeLinker : public TargetLinker {
   public:
    explicit Z80CartridgeLinker(Z80CartridgeLayout layout) : layout_(std::move(layout)) {}

    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::vector<ObjectFile> objs = objects;
        std::string initCalls;
        for (size_t i = 0; i < objs.size(); i++) {
            std::string renamed = std::string(kZ80RamInitLabel) + "_" + std::to_string(i);
            bool defines = false;
            for (auto &sym : objs[i].symbols) {
                if (sym.name != kZ80RamInitLabel) continue;
                sym.name = renamed;
                defines = defines || sym.isDefined;
            }
            for (auto &rel : objs[i].relocations) {
                if (rel.symbolName == kZ80RamInitLabel) rel.symbolName = renamed;
            }
            if (defines) initCalls += "    call " + renamed + "\n";
        }

        GenericLinkerConfig config;
        config.baseAddress = layout_.baseAddress;
        config.machineType = kZ80CoffMachine;
        config.dataBaseAddress = layout_.ramBase;
        config.entryObject = assembleZ80Object("org 0\n" + layout_.entryAsm(initCalls) + sharedCellsInRam());
        config.relocPatchers[kZ80RelocAbs16] = RelocKinds::patchAbs16;
        config.outputFormats = layout_.outputFormats;

        uint32_t ramUsed = config.entryObject.dataSize;
        for (const auto &obj : objs) ramUsed += obj.dataSize;
        if (layout_.ramBase + ramUsed > layout_.ramDataLimit) {
            throw std::runtime_error(layout_.machineName + " linker: the objects' globals need " +
                                     std::to_string(ramUsed) + " bytes of RAM, more than the " +
                                     std::to_string(layout_.ramDataLimit - layout_.ramBase) +
                                     " bytes left below the stack");
        }
        return GenericLinker(std::move(config)).merge(objs, gcSections);
    }

    std::vector<std::string> outputFormats() const override { return layout_.outputFormats; }

   private:
    Z80CartridgeLayout layout_;
};

}  // namespace

std::unique_ptr<TargetLinker> makeZ80CartridgeLinker(Z80CartridgeLayout layout) {
    return std::make_unique<Z80CartridgeLinker>(std::move(layout));
}

}  // namespace rcc
