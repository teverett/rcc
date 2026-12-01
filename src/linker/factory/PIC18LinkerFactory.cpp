#include "PIC18LinkerFactory.h"

#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "codegen/pic18/PIC18Assembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {
// Must mirror PIC18Codegen.cpp's whole-program entry sequence: clear FSR0H, point SP at SSTACK,
// run every object's global init routine (`initRoutines`), point NFP at FSTACK+1 (fn_main's
// prologue expects NFP to hold its new frame's address), call fn_main, halt.
std::string entryAsm(const std::vector<std::string> &initRoutines) {
    std::string text =
        "FSR0H = 0xFEA\n"
        "SP = 9\n"
        "SSTACK = 10\n"
        "FP = 34\n"
        "NFP = 35\n"
        "FSTACK = 36\n"
        "org 0\n"
        "START:\n"
        "    clrf FSR0H\n"
        "    movlw SSTACK\n"
        "    movwf SP\n";
    for (const auto &name : initRoutines) text += "    call " + name + "\n";
    text +=
        "    movlw FSTACK+1\n"
        "    movwf NFP\n"
        "    call fn_main\n"
        "HALT:\n"
        "    goto HALT\n";
    return text;
}

// GOTO/CALL's 20-bit word address k. value is a byte address, halved
// to get the word address (always exact: every instruction is one
// 16-bit word). Patched high-nibble, then mid, then low, each reading
// the lower byte(s) in their still-original, not-yet-patched state to
// compute the carry its own addition produces.
void patchGotoCallHiNibble(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint32_t addVal = value >> 1;
    uint32_t origLo = image[siteOffset - 3];
    uint32_t origMid = image[siteOffset - 1];
    uint32_t carryIntoMid = ((origLo & 0xFF) + (addVal & 0xFF) > 0xFF) ? 1u : 0u;
    uint32_t midSum = origMid + ((addVal >> 8) & 0xFF) + carryIntoMid;
    uint32_t carryIntoHi = (midSum > 0xFF) ? 1u : 0u;
    uint32_t hiNibble = ((image[siteOffset] & 0x0F) + ((addVal >> 16) & 0xF) + carryIntoHi) & 0xF;
    image[siteOffset] = static_cast<uint8_t>(0xF0 | hiNibble);
}
// k bits 8-15. Reads word1's still-original low byte for the carry.
void patchGotoCallMid(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint32_t addVal = value >> 1;
    uint32_t origLo = image[siteOffset - 2];
    uint32_t carryIntoMid = ((origLo & 0xFF) + (addVal & 0xFF) > 0xFF) ? 1u : 0u;
    uint32_t midSum = image[siteOffset] + ((addVal >> 8) & 0xFF) + carryIntoMid;
    image[siteOffset] = static_cast<uint8_t>(midSum & 0xFF);
}
// k bits 0-7. Patched last, after the higher-order patches have
// already read this byte's pre-patch value for their carries.
void patchGotoCallLo(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint32_t addVal = value >> 1;
    image[siteOffset] = static_cast<uint8_t>(image[siteOffset] + (addVal & 0xFF));
}

// Plain single-byte additive patch for data-space addresses, bounded by the PIC18F2420's 128-byte
// Access RAM (0x00-0x7F), the only data memory this target allocates.
void patchDataAbs8(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint32_t sum = image[siteOffset] + (value & 0xFF);
    if (sum >= kPIC18RamEnd) {
        std::ostringstream msg;
        msg << "PIC18LinkerFactory: linked data-space address 0x" << std::hex << sum
            << " is past the PIC18F2420's 128-byte Access RAM (0x00-0x7F) - too many globals across every "
               "linked object for this target";
        throw std::runtime_error(msg.str());
    }
    image[siteOffset] = static_cast<uint8_t>(sum);
}

// MOVLW's 8-bit literal field set to the low/next-8-bits byte of a code label's resolved byte
// address. The field is always 0 before linking (see PIC18Assembler.cpp's movlwcl/movlwch case),
// so the two bytes can be patched independently.
void patchCodeLo(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    image[siteOffset] = static_cast<uint8_t>(image[siteOffset] + (value & 0xFF));
}
void patchCodeHi(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    image[siteOffset] = static_cast<uint8_t>(image[siteOffset] + ((value >> 8) & 0xFF));
}

GenericLinkerConfig baseConfig() {
    GenericLinkerConfig config;
    config.baseAddress = kPIC18BaseAddress;
    config.machineType = kPIC18CoffMachine;
    config.relocPatchers[kPIC18RelocGotoCallHiNibble] = patchGotoCallHiNibble;
    config.relocPatchers[kPIC18RelocGotoCallMid] = patchGotoCallMid;
    config.relocPatchers[kPIC18RelocGotoCallLo] = patchGotoCallLo;
    config.relocPatchers[kPIC18RelocDataAbs8] = patchDataAbs8;
    config.relocPatchers[kPIC18RelocCodeLo] = patchCodeLo;
    config.relocPatchers[kPIC18RelocCodeHi] = patchCodeHi;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    config.dataBaseAddress = kPIC18DataBaseAddress;
    return config;
}

// A GenericLinker whose entry object is built per link, since it calls whichever init routines
// the input objects define; the linked program must also fit the chip's program and data memory.
class PIC18Linker : public TargetLinker {
   public:
    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::set<std::string> initRoutines;
        for (const auto &obj : objects) {
            for (const auto &sym : obj.symbols) {
                if (sym.isDefined && !sym.isData && sym.name.rfind(kPIC18InitPrefix, 0) == 0) {
                    initRoutines.insert(sym.name);
                }
            }
        }
        GenericLinkerConfig config = baseConfig();
        config.entryObject = assemblePIC18Object(entryAsm({initRoutines.begin(), initRoutines.end()}));
        ObjectFile linked = GenericLinker(std::move(config)).merge(objects, gcSections);
        checkPIC18ProgramSize(linked.textBytes.size() / 2);
        uint32_t dataEnd = kPIC18DataBaseAddress;
        for (const auto &obj : objects) dataEnd += obj.dataSize;
        if (dataEnd > kPIC18RamEnd) {
            std::ostringstream msg;
            msg << "PIC18 linker: Access RAM exhausted - the objects' globals end at 0x" << std::hex << dataEnd
                << ", past the PIC18F2420's 128-byte Access RAM (0x00-0x7F)";
            throw std::runtime_error(msg.str());
        }
        return linked;
    }
    std::vector<std::string> outputFormats() const override { return baseConfig().outputFormats; }
};

}  // namespace

std::unique_ptr<TargetLinker> makePIC18Linker() { return std::make_unique<PIC18Linker>(); }

}  // namespace rcc
