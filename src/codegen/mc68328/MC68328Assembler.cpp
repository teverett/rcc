#include "MC68328Assembler.h"

#include <stdexcept>
#include <string>

#include "codegen/m68k/M68kAssembler.h"

namespace rcc {

static_assert(kMC68328RelocAbs32 == kM68kRelocAbs32, "the shared encoder emits kM68kRelocAbs32 relocations");

namespace {

// Runs one of the shared 68000 encoder's entry points, re-labelling its errors with this
// target's assembler name.
template <typename F>
auto withOwnErrorPrefix(F &&assemble) -> decltype(assemble()) {
    static const std::string kSharedPrefix = "M68kAssembler: ";
    try {
        return assemble();
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        if (msg.compare(0, kSharedPrefix.size(), kSharedPrefix) == 0) msg = msg.substr(kSharedPrefix.size());
        throw std::runtime_error("MC68328Assembler: " + msg);
    }
}

}  // namespace

std::string assembleMC68328(const std::string &asmText) {
    return withOwnErrorPrefix([&] { return assembleM68k(asmText); });
}

ObjectFile assembleMC68328Object(const std::string &asmText) {
    ObjectFile obj = withOwnErrorPrefix([&] { return assembleM68kObject(asmText); });
    obj.machineType = kMC68328CoffMachine;
    return obj;
}

std::string assembleMC68328DebugMap(const std::string &asmText, const std::string &sourcePath,
                                    const std::vector<std::pair<std::string, bool>> &symbols,
                                    bool allowExternal) {
    return withOwnErrorPrefix([&] { return assembleM68kDebugMap(asmText, sourcePath, symbols, allowExternal); });
}

}  // namespace rcc
