#pragma once

#include <string>
#include <vector>

namespace rcc::parrotvm {

// One variant from Parrot's core op table (see ParrotOpTable.inc for the operand-kind codes).
struct OpInfo {
    const char *fullName;
    const char *name;
    int number;
    const char *kinds;
};

const std::vector<OpInfo> &opTable();

// Asm-block register numbers $I0-$I999 (and the N/S/P equivalents) belong to asm { } code; the
// code generator numbers its own temporaries from kFirstCodegenRegister up.
constexpr int kFirstCodegenRegister = 1000;

// Resolves one op instruction (`name operand, ...`, no label) the way IMCC picks a variant from
// its operand types. Label operands found are appended to `labelRefs`. Throws
// std::runtime_error with a message naming the offending text.
const OpInfo &resolveInstruction(const std::string &text, std::vector<std::string> &labelRefs);

struct AsmBlock {
    std::vector<std::string> definedLabels;
    std::vector<std::pair<std::string, int>> labelRefs;  // {label, source line}
};

// Checks every line of an asm { } block whose first text line is C source line `firstLine`.
// Throws std::runtime_error("line N: ...") for the first invalid line.
AsmBlock checkAsmBlock(const std::string &text, int firstLine);

}  // namespace rcc::parrotvm
