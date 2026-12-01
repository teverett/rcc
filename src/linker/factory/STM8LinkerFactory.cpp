#include "STM8LinkerFactory.h"

#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "codegen/stm8/STM8Assembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

const std::vector<std::string> kOutputFormats = {"raw", "coff", "elf", "aout"};

std::string hex(uint32_t v) {
    std::ostringstream o;
    o << "0x" << std::hex << std::uppercase << v;
    return o.str();
}

// Must match STM8Codegen.cpp's whole-program entry: vector table, stack, RAM clear, frame stack,
// every object's initializer, `main`, then the halt loop. Also declares the shared RAM cells.
std::string entryAsm(const std::string &initCalls) {
    std::ostringstream out;
    out << "org 0\n    int _start\n";
    for (uint32_t i = 1; i < kSTM8VectorCount; i++) out << "    int __unexpected_irq\n";
    out << "_start:\n"
        << "    ldw x,#" << kSTM8StackTop << "\n"
        << "    ldw sp,x\n"
        << "    clrw x\n"
        << "__clear_ram:\n"
        << "    clr (x)\n"
        << "    incw x\n"
        << "    cpw x,#" << kSTM8RamEnd << "\n"
        << "    jrne __clear_ram\n"
        << "    ldw x,#" << kSTM8FrameStackTop << "\n"
        << "    ldw fsp,x\n"
        << "    clrw x\n"
        << "    ldw fp,x\n"
        << initCalls << "    call fn_main\n"
        << "    ldw x,ac\n"
        << "__halt:\n"
        << "    jra __halt\n"
        << "__unexpected_irq:\n"
        << "    iret\n";
    for (const auto &[name, size] : stm8SharedCells()) out << name << ": ram " << size << "\n";
    return out.str();
}

class STM8Linker : public TargetLinker {
   public:
    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::vector<ObjectFile> objs = objects;
        std::string initCalls;
        uint32_t ramUsed = 0;
        for (const auto &[name, size] : stm8SharedCells()) ramUsed += static_cast<uint32_t>(size);
        for (size_t i = 0; i < objs.size(); i++) {
            ramUsed += objs[i].dataSize;
            std::string renamed = std::string(kSTM8InitLabel) + "_" + std::to_string(i);
            bool defines = false;
            for (auto &sym : objs[i].symbols) {
                if (sym.name != kSTM8InitLabel) continue;
                sym.name = renamed;
                defines = defines || sym.isDefined;
            }
            for (auto &rel : objs[i].relocations) {
                if (rel.symbolName == kSTM8InitLabel) rel.symbolName = renamed;
            }
            if (defines) initCalls += "    call " + renamed + "\n";
        }
        if (kSTM8RamBase + ramUsed > kSTM8RamDataLimit) {
            throw std::runtime_error("STM8 linker: the objects' globals need " + std::to_string(ramUsed) +
                                     " bytes of RAM, more than the " +
                                     std::to_string(kSTM8RamDataLimit - kSTM8RamBase) +
                                     " bytes below the frame stack");
        }
        GenericLinkerConfig config = baseConfig();
        config.entryObject = assembleSTM8Object(entryAsm(initCalls));
        ObjectFile linked = GenericLinker(std::move(config)).merge(objs, gcSections);
        if (kSTM8BaseAddress + linked.textBytes.size() > kSTM8FlashEnd) {
            throw std::runtime_error("STM8 linker: the program needs flash up to " +
                                     hex(static_cast<uint32_t>(kSTM8BaseAddress + linked.textBytes.size())) +
                                     ", past the " + hex(kSTM8FlashEnd) + " limit of 16-bit CALL/JP addressing");
        }
        return linked;
    }

    std::vector<std::string> outputFormats() const override { return kOutputFormats; }

   private:
    static GenericLinkerConfig baseConfig() {
        GenericLinkerConfig config;
        config.baseAddress = kSTM8BaseAddress;
        config.machineType = kSTM8CoffMachine;
        config.dataBaseAddress = kSTM8RamBase;
        config.relocPatchers[kSTM8RelocAbs16] = RelocKinds::patchAbs16BE;
        config.relocPatchers[kSTM8RelocAbs24] = patchSTM8Abs24;
        config.outputFormats = kOutputFormats;
        return config;
    }
};

}  // namespace

std::unique_ptr<TargetLinker> makeSTM8Linker() { return std::make_unique<STM8Linker>(); }

}  // namespace rcc
