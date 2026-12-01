#include "STM32Assembler.h"

#include <stdexcept>

#include "codegen/armm/ArmMAssembler.h"

namespace rcc {

namespace {

ArmMDialect stm32Dialect() {
    ArmMDialect d;
    d.machineType = kSTM32CoffMachine;
    d.relocMovWLo = kSTM32RelocMovWLo;
    d.relocMovTHi = kSTM32RelocMovTHi;
    d.relocBranch = kSTM32RelocBranch25;
    d.relocAbs32 = kSTM32RelocAbs32;
    d.relocateWords = true;
    d.separateRam = true;
    return d;
}

template <typename Fn>
auto withOwnErrorPrefix(Fn &&fn) -> decltype(fn()) {
    static const std::string kSharedPrefix = "ArmMAssembler: ";
    try {
        return fn();
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        if (msg.rfind(kSharedPrefix, 0) == 0) msg = msg.substr(kSharedPrefix.size());
        throw std::runtime_error("STM32Assembler: " + msg);
    }
}

}  // namespace

std::string assembleSTM32(const std::string &asmText) {
    return withOwnErrorPrefix([&] { return assembleArmM(asmText, stm32Dialect()); });
}

ObjectFile assembleSTM32Object(const std::string &asmText) {
    return withOwnErrorPrefix([&] { return assembleArmMObject(asmText, stm32Dialect()); });
}

std::string assembleSTM32DebugMap(const std::string &asmText, const std::string &sourcePath,
                                  const std::vector<std::pair<std::string, bool>> &symbols, bool allowExternal) {
    return withOwnErrorPrefix(
        [&] { return assembleArmMDebugMap(asmText, sourcePath, symbols, allowExternal, stm32Dialect()); });
}

}  // namespace rcc
