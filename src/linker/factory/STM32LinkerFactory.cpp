#include "STM32LinkerFactory.h"

#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "codegen/stm32/STM32Assembler.h"
#include "linker/GenericLinker.h"

namespace rcc {

namespace {

// Thumb-2 instructions are stored as two little-endian 16-bit halfwords in instruction order, not
// one plain 32-bit word.
uint16_t get16(const std::vector<uint8_t> &image, size_t idx) {
    return static_cast<uint16_t>(static_cast<uint16_t>(image[idx]) | (static_cast<uint16_t>(image[idx + 1]) << 8));
}
void put16(std::vector<uint8_t> &image, size_t idx, uint16_t v) {
    image[idx] = static_cast<uint8_t>(v & 0xFF);
    image[idx + 1] = static_cast<uint8_t>((v >> 8) & 0xFF);
}

// `movw`/`movt Rd,#imm16` (T3) imm4:i:imm3:imm8 split: bits [3:0],[10] of the first halfword,
// bits [14:12],[7:0] of the second.
uint16_t readImm16(uint16_t hw1, uint16_t hw2) {
    uint16_t imm4 = hw1 & 0xFu;
    uint16_t i = static_cast<uint16_t>((hw1 >> 10) & 1u);
    uint16_t imm3 = static_cast<uint16_t>((hw2 >> 12) & 0x7u);
    uint16_t imm8 = hw2 & 0xFFu;
    return static_cast<uint16_t>((imm4 << 12) | (i << 11) | (imm3 << 8) | imm8);
}
void writeImm16(uint16_t &hw1, uint16_t &hw2, uint16_t imm16) {
    uint16_t imm4 = static_cast<uint16_t>((imm16 >> 12) & 0xFu);
    uint16_t i = static_cast<uint16_t>((imm16 >> 11) & 1u);
    uint16_t imm3 = static_cast<uint16_t>((imm16 >> 8) & 0x7u);
    uint16_t imm8 = imm16 & 0xFFu;
    hw1 = static_cast<uint16_t>((hw1 & ~0x040Fu) | imm4 | (i << 10));
    hw2 = static_cast<uint16_t>((hw2 & ~0x70FFu) | (imm3 << 12) | imm8);
}

void patchStm32MovWLo(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint16_t hw1 = get16(image, siteOffset);
    uint16_t hw2 = get16(image, siteOffset + 2);
    uint16_t imm16 = static_cast<uint16_t>((readImm16(hw1, hw2) + (value & 0xFFFFu)) & 0xFFFFu);
    writeImm16(hw1, hw2, imm16);
    put16(image, siteOffset, hw1);
    put16(image, siteOffset + 2, hw2);
}

// High half: needs the carry out of the low half's addition, read from the already-patched
// sibling site 4 bytes earlier (`movw` is always immediately followed by `movt` for the same
// label, patched in that order).
void patchStm32MovTHi(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t) {
    uint16_t lowHw1 = get16(image, siteOffset - 4);
    uint16_t lowHw2 = get16(image, siteOffset - 2);
    uint32_t lowImm16 = readImm16(lowHw1, lowHw2);
    uint32_t carry = (lowImm16 + (value & 0xFFFFu)) > 0xFFFFu ? 1u : 0u;

    uint16_t hw1 = get16(image, siteOffset);
    uint16_t hw2 = get16(image, siteOffset + 2);
    uint16_t imm16 =
        static_cast<uint16_t>((readImm16(hw1, hw2) + ((value >> 16) & 0xFFFFu) + carry) & 0xFFFFu);
    writeImm16(hw1, hw2, imm16);
    put16(image, siteOffset, hw1);
    put16(image, siteOffset + 2, hw2);
}

// `bl`/`b.w` (T1 BL / T4 B) 25-bit PC-relative field, non-contiguous: S/imm10 in the first
// halfword, J1/J2/imm11 in the second, with J1/J2 each XORed against S and the matching I1/I2
// bit. The field starts zeroed, so this only writes, never adds. The offset is from the
// instruction's address + 4.
void patchStm32Branch25(std::vector<uint8_t> &image, uint32_t siteOffset, uint32_t value, uint32_t siteFinalAddr) {
    int32_t offset = static_cast<int32_t>(value) - static_cast<int32_t>(siteFinalAddr + 4);
    uint32_t val25 = static_cast<uint32_t>(offset) & 0x1FFFFFFu;
    uint32_t S = (val25 >> 24) & 1u, I1 = (val25 >> 23) & 1u, I2 = (val25 >> 22) & 1u;
    uint32_t imm10 = (val25 >> 12) & 0x3FFu, imm11 = (val25 >> 1) & 0x7FFu;
    uint32_t J1 = S ^ I1 ^ 1u, J2 = S ^ I2 ^ 1u;

    uint16_t hw1 = get16(image, siteOffset);
    uint16_t hw2 = get16(image, siteOffset + 2);
    hw1 = static_cast<uint16_t>((hw1 & ~0x07FFu) | (S << 10) | imm10);
    hw2 = static_cast<uint16_t>((hw2 & ~0x2FFFu) | (J1 << 13) | (J2 << 11) | imm11);
    put16(image, siteOffset, hw1);
    put16(image, siteOffset + 2, hw2);
}

// Must mirror STM32Codegen.cpp's whole-program `_start`: the two-word reset vector table
// (initial sp at the top of SRAM, reset handler with its Thumb bit set), clear SRAM, run every
// object's global init routine, call fn_main, halt with main's result in r0.
std::string entryAsm(const std::vector<std::string> &initRoutines) {
    std::ostringstream out;
    uint32_t ramEnd = kSTM32RamBaseAddress + kSTM32RamSize;
    out << "org 0\n"
        << "dw " << ramEnd << "\n"
        << "dw _start+1\n"
        << "_start:\n"
        << "    movw r0," << (kSTM32RamBaseAddress & 0xFFFFu) << "\n"
        << "    movt r0," << (kSTM32RamBaseAddress >> 16) << "\n"
        << "    movw r1," << (ramEnd & 0xFFFFu) << "\n"
        << "    movt r1," << (ramEnd >> 16) << "\n"
        << "    movs r2,0\n"
        << "__clear_ram:\n"
        << "    str r2,[r0],4\n"
        << "    cmp r0,r1\n"
        << "    blo __clear_ram\n";
    for (const auto &name : initRoutines) out << "    bl " << name << "\n";
    out << "    bl fn_main\n"
        << "halt:\n"
        << "    b halt\n";
    return out.str();
}

GenericLinkerConfig baseConfig() {
    GenericLinkerConfig config;
    config.baseAddress = kSTM32BaseAddress;
    config.machineType = kSTM32CoffMachine;
    config.dataBaseAddress = kSTM32RamBaseAddress;
    config.relocPatchers[kSTM32RelocAbs32] = RelocKinds::patchAbs32;
    config.relocPatchers[kSTM32RelocMovWLo] = patchStm32MovWLo;
    config.relocPatchers[kSTM32RelocMovTHi] = patchStm32MovTHi;
    config.relocPatchers[kSTM32RelocBranch25] = patchStm32Branch25;
    config.outputFormats = {"raw", "coff", "elf", "aout"};
    return config;
}

class STM32Linker : public TargetLinker {
   public:
    ObjectFile merge(const std::vector<ObjectFile> &objects, bool gcSections) const override {
        std::set<std::string> initRoutines;
        uint32_t ramUsed = 0;
        for (const auto &obj : objects) {
            ramUsed += obj.dataSize;
            for (const auto &sym : obj.symbols) {
                if (sym.isDefined && !sym.isData && sym.name.rfind(kSTM32InitPrefix, 0) == 0) {
                    initRoutines.insert(sym.name);
                }
            }
        }
        if (ramUsed > kSTM32RamSize) {
            throw std::runtime_error("STM32 linker: the objects' globals need " + std::to_string(ramUsed) +
                                     " bytes of RAM, more than the STM32F100RB's " +
                                     std::to_string(kSTM32RamSize) + "-byte SRAM");
        }
        GenericLinkerConfig config = baseConfig();
        config.entryObject = assembleSTM32Object(entryAsm({initRoutines.begin(), initRoutines.end()}));
        return GenericLinker(std::move(config)).merge(objects, gcSections);
    }
    std::vector<std::string> outputFormats() const override { return baseConfig().outputFormats; }
};

}  // namespace

std::unique_ptr<TargetLinker> makeSTM32Linker() { return std::make_unique<STM32Linker>(); }

}  // namespace rcc
