#include "STM8Codegen.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "STM8Assembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

std::string imm(long v) { return "#" + std::to_string(v); }

// The JRxx with the opposite condition.
std::string invertJr(const std::string &jr) {
    static const std::map<std::string, std::string> inv = {
        {"jreq", "jrne"},   {"jrne", "jreq"},   {"jrult", "jruge"}, {"jruge", "jrult"}, {"jrugt", "jrule"},
        {"jrule", "jrugt"}, {"jrslt", "jrsge"}, {"jrsge", "jrslt"}, {"jrsgt", "jrsle"}, {"jrsle", "jrsgt"},
        {"jrmi", "jrpl"},   {"jrpl", "jrmi"},   {"jrc", "jrnc"},    {"jrnc", "jrc"},
    };
    return inv.at(jr);
}

// `role`'s `words`-word scratch value as byte labels, least significant byte first. Each word is
// big-endian, so within one word the low byte (+1) comes before its high byte here.
std::vector<std::string> wideBytesLsbFirst(const char *role, int words) {
    std::vector<std::string> out;
    for (int i = 0; i < words; i++) {
        out.push_back(STM8Codegen::wideScratch(role, i) + "+1");
        out.push_back(STM8Codegen::wideScratch(role, i));
    }
    return out;
}

std::vector<std::string> wideBytesMsbFirst(const char *role, int words) {
    auto v = wideBytesLsbFirst(role, words);
    std::reverse(v.begin(), v.end());
    return v;
}
}  // namespace

std::string STM8Codegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(e.value);
    return e.slot ? label(e.slot) : label(e.func);
}

void STM8Codegen::copy16(const std::string &dst, const std::string &src) {
    emit("ldw", "x," + src);
    emit("ldw", dst + ",x");
}

void STM8Codegen::storeIndirect(const std::string &src) {
    emit("ldw", "y," + src);
    emit("ldw", "(x),y");
}

void STM8Codegen::loadIndirect(const std::string &dst) {
    emit("ldw", "x,(x)");
    emit("ldw", dst + ",x");
}

void STM8Codegen::emitBranch(const std::string &jr, const std::string &target) {
    std::string skip = newLabel();
    emit(invertJr(jr), skip);
    emit("jp", target);
    emitLabel(skip);
}

void STM8Codegen::materializeFlag(const std::string &jr) {
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit(jr, Ltrue);
    emit("clrw", "x");
    emit("jra", Ldone);
    emitLabel(Ltrue);
    emit("ldw", "x,#1");
    emitLabel(Ldone);
    emit("ldw", "ac,x");
}

void STM8Codegen::genSignFillByte() {
    std::string Lpos = newLabel(), Ldone = newLabel();
    emit("tnz", "a");
    emit("jrpl", Lpos);
    emit("ld", "a,#$FF");
    emit("jra", Ldone);
    emitLabel(Lpos);
    emit("clr", "a");
    emitLabel(Ldone);
}

void STM8Codegen::loadOperand(Type type) {
    if (widthOfType(type) == 1) {
        emit("ld", "a,(x)");
        emit("ld", "ac+1,a");
        if (type.isUnsigned) {
            emit("clr", "ac");
        } else {
            genSignFillByte();
            emit("ld", "ac,a");
        }
        return;
    }
    loadIndirect("ac");
}

void STM8Codegen::storeOperand(Type type) {
    if (widthOfType(type) == 1) {
        emit("ld", "a,ac+1");
        emit("ld", "(x),a");
        return;
    }
    storeIndirect("ac");
}

void STM8Codegen::popWideInto(const char *role, int words) {
    for (int i = 0; i < words; i++) {
        emit("popw", "x");
        emit("ldw", wideScratch(role, i) + ",x");
    }
}

void STM8Codegen::pushWideFrom(const char *role, int words) {
    for (int i = words - 1; i >= 0; i--) {
        emit("ldw", "x," + wideScratch(role, i));
        emit("pushw", "x");
    }
}

void STM8Codegen::genWideWordAddr(const ir::Slot *slot, int words, int wordIndex) {
    int byteOff = 2 * (words - 1 - wordIndex);
    if (slot->kind == ir::SlotKind::Global) {
        emit("ldw", "x,#" + label(slot) + (byteOff ? ("+" + std::to_string(byteOff)) : ""));
        return;
    }
    genSlotAddress(slot);
    if (byteOff > 0) emit("addw", "x," + imm(byteOff));
}

void STM8Codegen::genWideLoad(const ir::Slot *slot, int words) {
    for (int i = words - 1; i >= 0; i--) {
        genWideWordAddr(slot, words, i);
        emit("ldw", "x,(x)");
        emit("pushw", "x");
    }
}

void STM8Codegen::genWideLoadLiteral(long value, int words) {
    auto uv = static_cast<unsigned long>(value);
    for (int i = words - 1; i >= 0; i--) {
        emit("ldw", "x," + imm(static_cast<uint16_t>((uv >> (16 * i)) & 0xFFFF)));
        emit("pushw", "x");
    }
}

void STM8Codegen::genWideStore(const ir::Slot *slot, int words) {
    for (int i = 0; i < words; i++) {
        emit("popw", "x");
        emit("ldw", "bc,x");
        genWideWordAddr(slot, words, i);
        storeIndirect("bc");
    }
}

void STM8Codegen::pushWideFromAddress(const std::string &addrCell, int words) {
    for (int i = words - 1; i >= 0; i--) {
        int byteOff = 2 * (words - 1 - i);
        emit("ldw", "x," + addrCell);
        if (byteOff > 0) emit("addw", "x," + imm(byteOff));
        emit("ldw", "x,(x)");
        emit("pushw", "x");
    }
}

void STM8Codegen::popWideToAddress(const std::string &addrCell, int words) {
    for (int i = 0; i < words; i++) {
        int byteOff = 2 * (words - 1 - i);
        emit("popw", "x");
        emit("ldw", "bc,x");
        emit("ldw", "x," + addrCell);
        if (byteOff > 0) emit("addw", "x," + imm(byteOff));
        storeIndirect("bc");
    }
}

// Every byte-serial wide helper pops its operands into the "wa"/"wb" scratch cells and walks the
// bytes least significant first, chaining the carry/borrow through ADC/SBC.
void STM8Codegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    auto aBytes = wideBytesLsbFirst("a", words);
    auto bBytes = wideBytesLsbFirst("b", words);
    for (size_t k = 0; k < aBytes.size(); k++) {
        emit("ld", "a," + aBytes[k]);
        if (isAdd) {
            emit(k == 0 ? "add" : "adc", "a," + bBytes[k]);
        } else {
            emit(k == 0 ? "sub" : "sbc", "a," + bBytes[k]);
        }
        emit("ld", aBytes[k] + ",a");
    }
    pushWideFrom("a", words);
}

void STM8Codegen::negateCells(const char *role, int words) {
    auto bytes = wideBytesLsbFirst(role, words);
    for (const auto &b : bytes) emit("cpl", b);
    for (size_t k = 0; k < bytes.size(); k++) {
        emit("ld", "a," + bytes[k]);
        emit(k == 0 ? "add" : "adc", k == 0 ? "a,#1" : "a,#0");
        emit("ld", bytes[k] + ",a");
    }
}

void STM8Codegen::genWideNegate(int words) {
    popWideInto("a", words);
    negateCells("a", words);
    pushWideFrom("a", words);
}

void STM8Codegen::genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    const char *insn = op == "&" ? "and" : op == "|" ? "or" : "xor";
    auto aBytes = wideBytesLsbFirst("a", words);
    auto bBytes = wideBytesLsbFirst("b", words);
    for (size_t k = 0; k < aBytes.size(); k++) {
        emit("ld", "a," + aBytes[k]);
        emit(insn, "a," + bBytes[k]);
        emit("ld", aBytes[k] + ",a");
    }
    pushWideFrom("a", words);
}

void STM8Codegen::genWideEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    auto aBytes = wideBytesLsbFirst("a", words);
    auto bBytes = wideBytesLsbFirst("b", words);
    emit("clr", "lc");
    for (size_t k = 0; k < aBytes.size(); k++) {
        emit("ld", "a," + aBytes[k]);
        emit("xor", "a," + bBytes[k]);
        emit("or", "a,lc");
        emit("ld", "lc,a");
    }
    emit("tnz", "lc");
    materializeFlag(wantEqual ? "jreq" : "jrne");
}

// Compares most significant byte first; only that byte needs the signed comparison's sign-bit
// bias, since once a byte differs every byte after it compares a pure unsigned magnitude.
void STM8Codegen::genWideLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned, int words) {
    genExpr(a);
    genExpr(b);
    popWideInto("b", words);
    popWideInto("a", words);
    auto aBytes = wideBytesMsbFirst("a", words);
    auto bBytes = wideBytesMsbFirst("b", words);
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    std::string less = invert ? Lfalse : Ltrue, notLess = invert ? Ltrue : Lfalse;
    for (size_t idx = 0; idx < aBytes.size(); idx++) {
        bool top = idx == 0;
        emit("ld", "a," + bBytes[idx]);
        if (top && !isUnsigned) emit("xor", "a,#$80");
        emit("ld", "lc,a");
        emit("ld", "a," + aBytes[idx]);
        if (top && !isUnsigned) emit("xor", "a,#$80");
        emit("cp", "a,lc");
        if (idx + 1 < aBytes.size()) {
            std::string Lnext = newLabel();
            emit("jreq", Lnext);
            emitBranch("jrult", less);
            emit("jp", notLess);
            emitLabel(Lnext);
        } else {
            emitBranch("jrult", less);
            emit("jp", notLess);
        }
    }
    emitLabel(Lfalse);
    emit("clrw", "x");
    emit("jra", Ldone);
    emitLabel(Ltrue);
    emit("ldw", "x,#1");
    emitLabel(Ldone);
    emit("ldw", "ac,x");
}

void STM8Codegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned,
                                 int words) {
    if (op == "==") return genWideEqualityCompare(lhs, rhs, /*wantEqual=*/true, words);
    if (op == "!=") return genWideEqualityCompare(lhs, rhs, /*wantEqual=*/false, words);
    if (op == "<") return genWideLessCompare(lhs, rhs, /*invert=*/false, isUnsigned, words);
    if (op == ">") return genWideLessCompare(rhs, lhs, /*invert=*/false, isUnsigned, words);
    if (op == "<=") return genWideLessCompare(rhs, lhs, /*invert=*/true, isUnsigned, words);
    if (op == ">=") return genWideLessCompare(lhs, rhs, /*invert=*/true, isUnsigned, words);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// One bit per iteration, rotating through the carry flag byte to byte with the memory forms of
// SLL/RLC (left) or SRL/SRA/RRC (right; SRA keeps a signed value's sign bit).
void STM8Codegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words) {
    genExpr(lhs);
    genExpr(rhs);
    if (isWide(rhs.type)) {
        popWideInto("b", wordCountOf(rhs.type));
        emit("ld", "a,wb0+1");
    } else {
        emit("ld", "a,ac+1");
    }
    emit("ld", "lc,a");
    popWideInto("a", words);
    auto msbFirst = wideBytesMsbFirst("a", words);
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("tnz", "lc");
    emitBranch("jreq", Ldone);
    if (isLeft) {
        for (size_t idx = msbFirst.size(); idx-- > 0;) {
            emit(idx + 1 == msbFirst.size() ? "sll" : "rlc", msbFirst[idx]);
        }
    } else {
        for (size_t idx = 0; idx < msbFirst.size(); idx++) {
            emit(idx == 0 ? (isUnsigned ? "srl" : "sra") : "rrc", msbFirst[idx]);
        }
    }
    emit("dec", "lc");
    emit("jp", Lloop);
    emitLabel(Ldone);
    pushWideFrom("a", words);
}

// Shift-and-add: each round shifts the multiplier (wb) right one bit and, if that bit was set,
// adds the multiplicand (wa) into the product (wc); the multiplicand then shifts left.
void STM8Codegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    auto aLsb = wideBytesLsbFirst("a", words);
    auto bMsb = wideBytesMsbFirst("b", words);
    auto cLsb = wideBytesLsbFirst("c", words);
    for (const auto &c : cLsb) emit("clr", c);
    emit("mov", "lc," + imm(words * 16));
    std::string Lloop = newLabel(), Lskip = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    for (size_t i = 0; i < bMsb.size(); i++) emit(i == 0 ? "srl" : "rrc", bMsb[i]);
    emitBranch("jrc", Lskip + "_add");
    emit("jp", Lskip);
    emitLabel(Lskip + "_add");
    for (size_t k = 0; k < cLsb.size(); k++) {
        emit("ld", "a," + cLsb[k]);
        emit(k == 0 ? "add" : "adc", "a," + aLsb[k]);
        emit("ld", cLsb[k] + ",a");
    }
    emitLabel(Lskip);
    for (size_t k = 0; k < aLsb.size(); k++) emit(k == 0 ? "sll" : "rlc", aLsb[k]);
    emit("dec", "lc");
    emitBranch("jreq", Ldone);
    emit("jp", Lloop);
    emitLabel(Ldone);
    pushWideFrom("c", words);
}

// Restoring shift-subtract division of magnitudes: the dividend (wa) shifts left into the
// remainder (wc) one bit per round; whenever the remainder reaches the divisor (wb) it is
// subtracted and the quotient bit (wa's new bit 0) set. A signed division divides magnitudes and
// then negates the quotient if the operand signs differed (sg bit 1) and the remainder if the
// dividend was negative (sg bit 0), truncating toward zero as C requires.
void STM8Codegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned,
                                int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    if (!isUnsigned) {
        emit("clr", "sg");
        std::string Lpos = newLabel(), Lneg = newLabel();
        emit("ld", "a," + wideScratch("a", words - 1));
        emitBranch("jrmi", Lneg);
        emit("jp", Lpos);
        emitLabel(Lneg);
        negateCells("a", words);
        emit("bset", "sg,#0");
        emit("bcpl", "sg,#1");
        emitLabel(Lpos);
        std::string Lpos2 = newLabel(), Lneg2 = newLabel();
        emit("ld", "a," + wideScratch("b", words - 1));
        emitBranch("jrmi", Lneg2);
        emit("jp", Lpos2);
        emitLabel(Lneg2);
        negateCells("b", words);
        emit("bcpl", "sg,#1");
        emitLabel(Lpos2);
    }
    auto aLsb = wideBytesLsbFirst("a", words);
    auto bLsb = wideBytesLsbFirst("b", words);
    auto cLsb = wideBytesLsbFirst("c", words);
    auto bMsb = wideBytesMsbFirst("b", words);
    auto cMsb = wideBytesMsbFirst("c", words);
    for (const auto &c : cLsb) emit("clr", c);
    emit("mov", "lc," + imm(words * 16));
    std::string Lloop = newLabel(), Lge = newLabel(), Lnext = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    for (size_t k = 0; k < aLsb.size(); k++) emit(k == 0 ? "sll" : "rlc", aLsb[k]);
    for (const auto &c : cLsb) emit("rlc", c);
    for (size_t i = 0; i < cMsb.size(); i++) {
        emit("ld", "a," + cMsb[i]);
        emit("cp", "a," + bMsb[i]);
        emitBranch("jrugt", Lge);
        emitBranch("jrult", Lnext);
    }
    emitLabel(Lge);
    for (size_t k = 0; k < cLsb.size(); k++) {
        emit("ld", "a," + cLsb[k]);
        emit(k == 0 ? "sub" : "sbc", "a," + bLsb[k]);
        emit("ld", cLsb[k] + ",a");
    }
    emit("bset", wideScratch("a", 0) + "+1,#0");
    emitLabel(Lnext);
    emit("dec", "lc");
    emitBranch("jreq", Ldone);
    emit("jp", Lloop);
    emitLabel(Ldone);
    const char *result = wantRemainder ? "c" : "a";
    if (!isUnsigned) {
        std::string Lkeep = newLabel(), Lfix = newLabel();
        emit("btjt", std::string("sg,#") + (wantRemainder ? "0" : "1") + "," + Lfix);
        emit("jp", Lkeep);
        emitLabel(Lfix);
        negateCells(result, words);
        emitLabel(Lkeep);
    }
    pushWideFrom(result, words);
}

void STM8Codegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    if (!fromWide && !toWide) {
        genExpr(*e.lhs);
        narrowAcTo(to);
        return;
    }
    if (fromWide && !toWide) {
        int words = wordCountOf(from);
        genExpr(*e.lhs);
        popWideInto("a", words);
        copy16("ac", wideScratch("a", 0));
        narrowAcTo(to);
        return;
    }
    if (!fromWide && toWide) {
        int toWords = wordCountOf(to);
        genExpr(*e.lhs);
        copy16(wideScratch("a", 0), "ac");
        // A pointer has no sign: from.isUnsigned describes its pointee, not the pointer.
        bool extendUnsigned = isPointer(from) || from.isUnsigned;
        if (extendUnsigned) {
            emit("clr", "a");
        } else {
            emit("ld", "a,ac");
            genSignFillByte();
        }
        for (int i = 1; i < toWords; i++) {
            emit("ld", wideScratch("a", i) + ",a");
            emit("ld", wideScratch("a", i) + "+1,a");
        }
        pushWideFrom("a", toWords);
        return;
    }
    int fromWords = wordCountOf(from);
    int toWords = wordCountOf(to);
    genExpr(*e.lhs);
    popWideInto("a", fromWords);
    if (toWords > fromWords) {
        if (from.isUnsigned) {
            emit("clr", "a");
        } else {
            emit("ld", "a," + wideScratch("a", fromWords - 1));
            genSignFillByte();
        }
        for (int i = fromWords; i < toWords; i++) {
            emit("ld", wideScratch("a", i) + ",a");
            emit("ld", wideScratch("a", i) + "+1,a");
        }
    }
    pushWideFrom("a", toWords);
}

namespace {
int elemBytesOf(Type t, int width) { return isAggregateValue(t) ? static_cast<int>(t.structSize) : width; }
}  // namespace

// Startup code storing `slot`'s initial value; RAM is already zeroed, so zero values are skipped.
void STM8Codegen::genGlobalInit(const ir::Slot *slot) {
    const std::string lbl = label(slot);
    auto at = [&](int off) { return off ? lbl + "+" + std::to_string(off) : lbl; };
    auto storeWords = [&](int off, unsigned long v, int width) {
        for (int i = width / 2 - 1, k = 0; i >= 0; i--, k++) {
            uint16_t w = static_cast<uint16_t>((v >> (16 * i)) & 0xFFFF);
            if (w == 0) continue;
            emit("ldw", "x," + imm(w));
            emit("ldw", at(off + 2 * k) + ",x");
        }
    };
    if (slot->arraySize > 0) {
        if (isAggregateValue(slot->type)) return;
        int w = widthOfType(slot->type);
        for (size_t i = 0; i < slot->arrayInit.size(); i++) {
            const ir::ArrayInitElem &el = slot->arrayInit[i];
            int off = static_cast<int>(i) * w;
            if (el.isSymbol) {
                emit("ldw", "x,#" + arrayElemText(el));
                emit("ldw", at(off + w - 2) + ",x");
            } else if (w == 1) {
                if (static_cast<uint8_t>(el.value) != 0) emit("mov", at(off) + "," + imm(static_cast<uint8_t>(el.value)));
            } else {
                storeWords(off, static_cast<unsigned long>(el.value), w);
            }
        }
        return;
    }
    if (isAggregateValue(slot->type) || !slot->hasInit || slot->initValue == 0) return;
    int w = widthOfType(slot->type);
    if (w == 1) {
        emit("mov", lbl + "," + imm(static_cast<uint8_t>(slot->initValue)));
    } else {
        storeWords(0, static_cast<unsigned long>(slot->initValue), w);
    }
}

std::string STM8Codegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main" && !fn->isExternal) mainFn = fn.get();
    }

    // --dump-asm wants one file per input: code/init/RAM text is sliced into perFileAsm_ by the
    // ranges recorded below.
    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges, initRanges, ramRanges;

    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global || slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t ramStart = ramTrailer_.size();
        size_t initStart = static_cast<size_t>(code_.tellp());
        int w = elemBytesOf(slot->type, widthOfType(slot->type));
        int bytes = slot->arraySize > 0 ? w * static_cast<int>(slot->arraySize) : w;
        ramTrailer_.push_back(label(slot.get()) + ": ram " + std::to_string(std::max(bytes, 1)) + "  ; " +
                              slot->sourceName);
        genGlobalInit(slot.get());
        ramRanges.push_back({slot->sourceFile, ramStart, ramTrailer_.size()});
        initRanges.push_back({slot->sourceFile, initStart, static_cast<size_t>(code_.tellp())});
    }
    std::string initCode = code_.str();
    code_.str("");

    emitRaw("org " + std::to_string(objectMode ? 0 : kSTM8BaseAddress));
    if (!objectMode) {
        if (!mainFn) err(0, "no 'main' function defined");
        // Interrupt vector table: each entry is an INT instruction holding the handler address.
        emit("int", "_start");
        for (uint32_t i = 1; i < kSTM8VectorCount; i++) emit("int", "__unexpected_irq");
        emitLabel("_start");
        emit("ldw", "x," + imm(kSTM8StackTop));
        emit("ldw", "sp,x");
        // RAM is undefined at power-on: zero all of it before any initializer runs.
        emit("clrw", "x");
        emitLabel("__clear_ram");
        emit("clr", "(x)");
        emit("incw", "x");
        emit("cpw", "x," + imm(kSTM8RamEnd));
        emit("jrne", "__clear_ram");
        emit("ldw", "x," + imm(kSTM8FrameStackTop));
        emit("ldw", "fsp,x");
        emit("clrw", "x");
        emit("ldw", "fp,x");
        emitVerbatim(initCode);
        emit("call", label(mainFn));
        // main's result is in `ac` (and `x`) once execution reaches the halt loop.
        emit("ldw", "x,ac");
        emitLabel("__halt");
        emit("jra", "__halt");
        emitLabel("__unexpected_irq");
        emit("iret");
        emitRaw("");
    } else if (!initCode.empty()) {
        // Under separate compilation this object's initializers run from its own routine, which
        // STM8LinkerFactory.cpp's entry sequence calls before `main`.
        emitLabel(kSTM8InitLabel);
        emitVerbatim(initCode);
        emit("ret");
        emitRaw("");
    }

    for (const auto &fb : prog.functionBodies) {
        size_t start = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, start, static_cast<size_t>(code_.tellp())});
    }

    if (!objectMode) {
        // Every function shares these cells; under separate compilation the linker's entry
        // object declares them instead.
        for (const auto &[name, size] : stm8SharedCells()) emitRaw(name + ": ram " + std::to_string(size));
    }
    for (const auto &line : ramTrailer_) emitRaw(line);

    std::string codeStr = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);
    for (const auto &[file, s, e] : initRanges) perFileAsm_[file] += initCode.substr(s, e - s);
    for (const auto &[file, s, e] : ramRanges) {
        for (size_t i = s; i < e; i++) perFileAsm_[file] += ramTrailer_[i] + "\n";
    }
    return codeStr;
}

std::map<std::string, std::string> STM8Codegen::perFileAsm() const { return perFileAsm_; }

void STM8Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    currentFunction_ = fn.func;
    genPrologue(*fn.func);
    genStmt(*fn.body);
    genEpilogue(*fn.func);
    currentFunction_ = nullptr;
    emitRaw("");
}

// --- Per-call frame management ------------------------------------------
//
// Layout, growing down from `fp` (the saved caller's `fp`, the first word pushed for this call):
//
//   fp+2 and up              incoming arguments, param 0 lowest (a wide one most
//                            significant word first)
//   fp                       this call's saved caller's `fp`
//   fp-2 .. fp-frameSize     this function's Local storage
//
// `fp`/`fsp` are RAM cells, not registers; the real hardware `sp` holds only return addresses
// and the binary operators' saved left operands.
void STM8Codegen::pushFrameWord(const std::string &cell) {
    emit("ldw", "x,fsp");
    emit("subw", "x,#2");
    emit("ldw", "fsp,x");
    storeIndirect(cell);
}

void STM8Codegen::genPrologue(const ir::Function &fn) {
    pushFrameWord("fp");
    copy16("fp", "fsp");
    if (fn.frameSize > 0) {
        emit("ldw", "x,fp");
        emit("subw", "x," + imm(fn.frameSize));
        emit("ldw", "fsp,x");
    }
}

// Resets `fsp` past this call's incoming arguments too, so the callee pops its own arguments.
// Uses `bc`, never `ac`, since `ac` already holds the return value.
void STM8Codegen::genEpilogue(const ir::Function &fn) {
    emit("ldw", "x,fp");
    loadIndirect("bc");
    int frameTop = 2;
    for (const ir::Slot *p : fn.params) frameTop += std::max(widthOfType(p->type), 2);
    emit("ldw", "x,fp");
    emit("addw", "x," + imm(frameTop));
    emit("ldw", "fsp,x");
    copy16("fp", "bc");
    emit("ret");
}

void STM8Codegen::genSlotAddress(const ir::Slot *slot) {
    if (slot->kind == ir::SlotKind::Global) {
        emit("ldw", "x,#" + label(slot));
        return;
    }
    if (slot->kind == ir::SlotKind::Param) {
        // frameOffset counts from below a saved-fp-plus-return-address pair; only the saved fp
        // is on the frame stack here (the return address is on the hardware stack). A `char`
        // argument is pushed as a whole big-endian word, so its byte is the word's second.
        emit("ldw", "x,fp");
        emit("addw", "x," + imm(slot->frameOffset - 2 + (widthOfType(slot->type) == 1 ? 1 : 0)));
        return;
    }
    // Every Local, wide scalars included, ascends from its lowest address.
    emit("ldw", "x,fp");
    emit("subw", "x," + imm(ir::localLowOffset(*slot, typeWidths())));
}

void STM8Codegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            testTruthy(*s.cond);
            std::string Lelse = s.elseStmt ? newLabel() : "";
            std::string Ldone = newLabel();
            emitBranch("jreq", s.elseStmt ? Lelse : Ldone);
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("jp", Ldone);
                emitLabel(Lelse);
                genStmt(*s.elseStmt);
            }
            emitLabel(Ldone);
            return;
        }
        case ir::StmtKind::While: {
            std::string Lstart = newLabel(), Lend = newLabel();
            std::string Lcont = s.postStmt ? newLabel() : Lstart;
            emitLabel(Lstart);
            genExpr(*s.cond);
            testTruthy(*s.cond);
            emitBranch("jreq", Lend);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("jp", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break:
            emit("jp", loopLabels_.back().second);
            return;
        case ir::StmtKind::Continue:
            emit("jp", loopLabels_.back().first);
            return;
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                // A wide value is returned in the "wa" scratch cells; the Call case pushes it back.
                if (isWide(s.initOrReturnOrExpr->type)) popWideInto("a", wordCountOf(s.initOrReturnOrExpr->type));
            }
            genEpilogue(*currentFunction_);
            return;
        }
        case ir::StmtKind::LocalDecl: {
            // A Local's storage is reserved by genPrologue(); an array initializer stores every
            // element each time the declaration runs, since each call gets a fresh frame.
            const ir::Slot *slot = s.declSlot;
            if (slot->arraySize > 0) {
                int w = elemBytesOf(slot->type, widthOfType(slot->type));
                for (size_t i = 0; i < slot->arrayInit.size(); i++) {
                    const ir::ArrayInitElem &elem = slot->arrayInit[i];
                    int off = static_cast<int>(i) * w;
                    if (elem.isSymbol) {
                        if (elem.slot && elem.slot->kind != ir::SlotKind::Global) {
                            genSlotAddress(elem.slot);
                            emit("ldw", "ac,x");
                        } else {
                            emit("ldw", "x,#" + arrayElemText(elem));
                            emit("ldw", "ac,x");
                        }
                        genSlotAddress(slot);
                        emit("addw", "x," + imm(off + w - 2));
                        storeIndirect("ac");
                        continue;
                    }
                    genSlotAddress(slot);
                    if (off > 0) emit("addw", "x," + imm(off));
                    if (w == 1) {
                        emit("ld", "a," + imm(static_cast<uint8_t>(elem.value)));
                        emit("ld", "(x),a");
                        continue;
                    }
                    auto uv = static_cast<unsigned long>(elem.value);
                    for (int j = w / 2 - 1; j >= 0; j--) {
                        emit("ldw", "y," + imm(static_cast<uint16_t>((uv >> (16 * j)) & 0xFFFF)));
                        emit("ldw", "(x),y");
                        if (j > 0) emit("addw", "x,#2");
                    }
                }
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                if (isWide(slot->type)) {
                    genWideStore(slot, wordCountOf(slot->type));
                } else {
                    genSlotAddress(slot);
                    storeOperand(slot->type);
                }
            }
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            // A discarded wide value still sits on the hardware stack.
            if (isWide(s.initOrReturnOrExpr->type)) {
                emit("addw", "sp," + imm(2 * wordCountOf(s.initOrReturnOrExpr->type)));
            }
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            // `__asmline` lets STM8Assembler.cpp report an error inside the block against its C
            // source line.
            emit("__asmline", s.line);
            emitVerbatim(s.asmText);
            emit("__asmline", 0);
            return;
        }
        case ir::StmtKind::Label:
            emitLabel(irLabel(s.labelId));
            return;
        case ir::StmtKind::Goto:
            emit("jp", irLabel(s.labelId));
            return;
    }
}

void STM8Codegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                genWideLoadLiteral(e.intValue, wordCountOf(e.type));
                return;
            }
            emit("ldw", "x," + imm(static_cast<uint16_t>(e.intValue)));
            emit("ldw", "ac,x");
            return;
        }
        case ir::ExprKind::Var: {
            if (isWide(e.slot->type)) {
                genWideLoad(e.slot, wordCountOf(e.slot->type));
                return;
            }
            if (e.slot->kind == ir::SlotKind::Global && widthOfType(e.slot->type) == 2) {
                copy16("ac", label(e.slot));
                return;
            }
            genSlotAddress(e.slot);
            loadOperand(e.slot->type);
            return;
        }
        case ir::ExprKind::Index:
            genIndex(e);
            return;
        case ir::ExprKind::Assign: {
            if (e.lhs) {  // slot[idx] = rhs
                if (isWide(e.slot->type)) {
                    // The stored value stays on the hardware stack as the expression's result.
                    int words = wordCountOf(e.slot->type);
                    genExpr(*e.rhs);
                    genIndexAddr(e.slot, *e.lhs);
                    popWideInto("b", words);
                    pushWideFrom("b", words);
                    pushWideFrom("b", words);
                    popWideToAddress("ptr", words);
                    return;
                }
                genIndexAddr(e.slot, *e.lhs);
                emit("ldw", "x,ptr");
                emit("pushw", "x");
                genExpr(*e.rhs);
                emit("popw", "x");
                storeOperand(e.slot->type);
                return;
            }
            if (isWide(e.slot->type)) {
                int words = wordCountOf(e.slot->type);
                genExpr(*e.rhs);
                popWideInto("b", words);
                pushWideFrom("b", words);
                pushWideFrom("b", words);
                genWideStore(e.slot, words);
                return;
            }
            genExpr(*e.rhs);
            if (e.slot->kind == ir::SlotKind::Global && widthOfType(e.slot->type) == 2) {
                copy16(label(e.slot), "ac");
            } else {
                genSlotAddress(e.slot);
                storeOperand(e.slot->type);
            }
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);
                genCompoundThroughPtr(e);
                return;
            }
            // A Global's label or a Local/Param's fp-relative address has no side effects, so
            // it's recomputed after evaluating rhs rather than held across it.
            genExpr(*e.rhs);
            copy16("dx", "ac");
            genSlotAddress(e.slot);
            loadOperand(e.slot->type);
            copy16("bc", "ac");  // bc = old, ac = rhs - genCompoundOp()'s preconditions
            copy16("ac", "dx");
            if (e.yieldOld) copy16("cx", "bc");
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowAcTo(e.type);
            genSlotAddress(e.slot);
            storeOperand(e.slot->type);
            if (e.yieldOld) copy16("ac", "cx");
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testTruthy(*e.lhs);
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emitBranch("jreq", Lelse);
            genExpr(*e.rhs);
            emit("jp", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);
            copy16("ptr", "ac");
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            // Stores at e.type's width/signedness: the pointee type of a typed pointer, or a
            // plain word for an untyped int used as an address.
            genExpr(*e.lhs);
            if (isWide(e.type)) {
                emit("ldw", "x,ac");
                emit("pushw", "x");
                genExpr(*e.rhs);
                popWideInto("b", wordCountOf(e.type));
                emit("popw", "x");
                emit("ldw", "ptr,x");
                pushWideFrom("b", wordCountOf(e.type));
                pushWideFrom("b", wordCountOf(e.type));
                popWideToAddress("ptr", wordCountOf(e.type));
                return;
            }
            emit("ldw", "x,ac");
            emit("pushw", "x");
            genExpr(*e.rhs);
            emit("popw", "x");
            storeOperand(e.type);
            return;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                genExpr(*e.rhs);
                if (isWide(e.rhs->type)) {
                    genWideNegate(wordCountOf(e.rhs->type));
                } else {
                    emit("ldw", "x,ac");
                    emit("negw", "x");
                    emit("ldw", "ac,x");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);
                if (isWide(e.type)) {
                    copy16("ptr", "ac");
                    pushWideFromAddress("ptr", wordCountOf(e.type));
                } else {
                    emit("ldw", "x,ac");
                    loadOperand(e.type);
                }
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                if (isWide(e.rhs->type)) {
                    int words = wordCountOf(e.rhs->type);
                    popWideInto("a", words);
                    for (int i = 0; i < words; i++) {
                        std::string cell = wideScratch("a", i);
                        emit("ldw", "x," + cell);
                        emit("cplw", "x");
                        emit("ldw", cell + ",x");
                    }
                    pushWideFrom("a", words);
                } else {
                    emit("ldw", "x,ac");
                    emit("cplw", "x");
                    emit("ldw", "ac,x");
                }
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            // Pushed last argument first, so param 0 lands at fp+2. A wide argument's words
            // (least significant on top of the hardware stack) are frame-pushed least
            // significant first, leaving the most significant word at the lowest address.
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    int words = wordCountOf(e.args[i]->type);
                    for (int w = 0; w < words; w++) {
                        emit("popw", "x");
                        emit("ldw", "ac,x");
                        pushFrameWord("ac");
                    }
                } else {
                    pushFrameWord("ac");
                }
            }
            emit("call", label(e.func));
            if (isWide(e.type)) pushWideFrom("a", wordCountOf(e.type));
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same argument convention as the Call case above - the callee's own entry
            // address is evaluated LAST, after every argument is already pushed, since
            // genExpr() uses `ac`/`x` as its own working registers and would otherwise
            // clobber it before the call.
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    int words = wordCountOf(e.args[i]->type);
                    for (int w = 0; w < words; w++) {
                        emit("popw", "x");
                        emit("ldw", "ac,x");
                        pushFrameWord("ac");
                    }
                } else {
                    pushFrameWord("ac");
                }
            }
            genExpr(*e.lhs);
            emit("ldw", "x,ac");
            emit("call", "(x)");
            return;
        }
        case ir::ExprKind::Binary:
            genBinary(e);
            return;
        case ir::ExprKind::Intrinsic:
            emit(e.op == "ion" ? "rim" : "sim");
            return;
        case ir::ExprKind::Convert:
            genConvert(e);
            return;
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

void STM8Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);
    emit("ldw", "x,ac");
    int elem = elemBytesOf(slot->type, widthOfType(slot->type));
    if (isAggregateValue(slot->type)) {
        emit("ldw", "y," + imm(elem));
        emit("ldw", "bc,y");
        copy16("dx", "ac");
        genNarrowMul();
        emit("ldw", "x,ac");
    } else {
        for (int i = 0; i < elemShift(slot->type); i++) emit("sllw", "x");
    }
    emit("ldw", "ptr,x");
    genSlotAddress(slot);
    if (slot->arraySize > 0) {
        emit("addw", "x,ptr");
        emit("ldw", "ptr,x");
        return;
    }
    // A pointer variable: base (the pointer's value) plus the scaled index.
    emit("ldw", "x,(x)");
    emit("addw", "x,ptr");
    emit("ldw", "ptr,x");
}

void STM8Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    if (isWide(e.slot->type)) {
        pushWideFromAddress("ptr", wordCountOf(e.slot->type));
        return;
    }
    emit("ldw", "x,ptr");
    loadOperand(e.slot->type);
}

void STM8Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        genSlotAddress(operand.slot);
        emit("ldw", "ac,x");
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        copy16("ac", "ptr");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("ldw", "x,#" + label(operand.func));
        emit("ldw", "ac,x");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

// Every binary op keeps its left operand on the hardware stack while the right one is
// evaluated, since a nested expression may reuse any named cell.
void STM8Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    int words = wide ? wordCountOf(operandType) : 1;
    if (op == "+" || op == "-") {
        if (wide) return genWideAdd(*e.lhs, *e.rhs, op == "+", words);
        genExpr(*e.lhs);
        emit("ldw", "x,ac");
        emit("pushw", "x");
        genExpr(*e.rhs);
        emit("popw", "x");
        emit(op == "+" ? "addw" : "subw", "x,ac");
        emit("ldw", "ac,x");
        return;
    }
    if (op == "*") {
        if (wide) return genWideMul(*e.lhs, *e.rhs, words);
        return genMul(*e.lhs, *e.rhs);
    }
    if (op == "/" || op == "%") {
        if (wide) return genWideDivMod(*e.lhs, *e.rhs, op == "%", isUnsigned || e.rhs->type.isUnsigned, words);
        return genDivMod(*e.lhs, *e.rhs, op == "%", isUnsigned || e.rhs->type.isUnsigned);
    }
    if (op == "&" || op == "|" || op == "^") {
        if (wide) return genWideBitwise(*e.lhs, *e.rhs, op, words);
        return genBitwise(op, *e.lhs, *e.rhs);
    }
    if (op == "<<" || op == ">>") {
        if (wide) return genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned, words);
        return genShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
    }
    if (op == "&&") return genLogicalAnd(*e.lhs, *e.rhs);
    if (op == "||") return genLogicalOr(*e.lhs, *e.rhs);
    if (wide) return genWideCompare(op, *e.lhs, *e.rhs, isUnsigned || e.rhs->type.isUnsigned, words);
    genCompare(op, *e.lhs, *e.rhs, isUnsigned || e.rhs->type.isUnsigned);
}

void STM8Codegen::genBitwise(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("ldw", "x,ac");
    emit("pushw", "x");
    genExpr(rhs);
    emit("popw", "x");
    emit("ldw", "bc,x");
    genCompoundOp(op, Type{BaseType::Int, false}, false);
}

void STM8Codegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("ldw", "x,ac");
    emit("pushw", "x");
    genExpr(rhs);
    if (isWide(rhs.type)) {
        popWideInto("b", wordCountOf(rhs.type));
        emit("ld", "a,wb0+1");
    } else {
        emit("ld", "a,ac+1");
    }
    emit("ld", "lc,a");
    emit("popw", "x");
    emit("ldw", "bc,x");
    genNarrowShiftLoop(isLeft, isUnsigned);
}

void STM8Codegen::genNarrowShiftLoop(bool isLeft, bool isUnsigned) {
    std::string Lloop = newLabel(), Ldone = newLabel();
    emit("ldw", "x,bc");
    emitLabel(Lloop);
    emit("tnz", "lc");
    emit("jreq", Ldone);
    emit(isLeft ? "sllw" : isUnsigned ? "srlw" : "sraw", "x");
    emit("dec", "lc");
    emit("jra", Lloop);
    emitLabel(Ldone);
    emit("ldw", "ac,x");
}

void STM8Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("ldw", "x,ac");
    emit("pushw", "x");
    genExpr(rhs);
    copy16("dx", "ac");
    emit("popw", "x");
    emit("ldw", "bc,x");
    genNarrowMul();
}

// `MUL X,A` multiplies `a` by `x`'s low byte into all of `x`. A 16x16 product's high*high term
// only affects bits >= 16, and only the low bytes of the two cross terms land inside the result,
// so: low*low, plus (high(bc)*low(dx) + low(bc)*high(dx)) & 0xFF added into its high byte.
void STM8Codegen::genNarrowMul() {
    emit("ldw", "x,bc");  // x = bcL * dxL
    emit("ld", "a,dx+1");
    emit("mul", "x,a");
    emit("ldw", "ac,x");
    emit("ld", "a,bc");  // lc = low(bcH * dxL)
    emit("ld", "xl,a");
    emit("ld", "a,dx+1");
    emit("mul", "x,a");
    emit("ld", "a,xl");
    emit("ld", "lc,a");
    emit("ldw", "x,bc");  // a = low(bcL * dxH)
    emit("ld", "a,dx");
    emit("mul", "x,a");
    emit("ld", "a,xl");
    emit("add", "a,lc");
    emit("add", "a,ac");
    emit("ld", "ac,a");
}

void STM8Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("ldw", "x,ac");
    emit("pushw", "x");
    genExpr(rhs);
    copy16("bc", "ac");
    emit("popw", "x");
    emit("ldw", "dx,x");
    genNarrowDivMod(wantRemainder, isUnsigned);
}

// DIVW divides unsigned 16-bit values; a signed division divides the magnitudes, then negates
// the quotient if the signs differed (sg bit 1) and the remainder if the dividend was negative
// (sg bit 0), which truncates toward zero as C requires.
void STM8Codegen::genNarrowDivMod(bool wantRemainder, bool isUnsigned) {
    if (!isUnsigned) {
        std::string L1 = newLabel(), L2 = newLabel();
        emit("clr", "sg");
        emit("ld", "a,dx");
        emit("jrpl", L1);
        emit("ldw", "x,dx");
        emit("negw", "x");
        emit("ldw", "dx,x");
        emit("bset", "sg,#0");
        emit("bcpl", "sg,#1");
        emitLabel(L1);
        emit("ld", "a,bc");
        emit("jrpl", L2);
        emit("ldw", "x,bc");
        emit("negw", "x");
        emit("ldw", "bc,x");
        emit("bcpl", "sg,#1");
        emitLabel(L2);
    }
    emit("ldw", "x,dx");
    emit("ldw", "y,bc");
    emit("divw", "x,y");
    emit("ldw", wantRemainder ? "ac,y" : "ac,x");
    if (!isUnsigned) {
        std::string Lskip = newLabel();
        emit("btjf", std::string("sg,#") + (wantRemainder ? "0" : "1") + "," + Lskip);
        emit("ldw", "x,ac");
        emit("negw", "x");
        emit("ldw", "ac,x");
        emitLabel(Lskip);
    }
}

void STM8Codegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned || rhsUnsigned;
    if (op == "+" || op == "-") {
        emit("ldw", "x,bc");
        emit(op == "+" ? "addw" : "subw", "x,ac");
        emit("ldw", "ac,x");
        return;
    }
    if (op == "*") {
        copy16("dx", "ac");
        genNarrowMul();
        return;
    }
    if (op == "/" || op == "%") {
        // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
        // *narrower* unsigned type (e.g. `unsigned char`) promotes to plain signed `int` first,
        // same as a signed one, so the plain `isUnsigned` above (correct for `<<`/`>>`, which
        // really does want the storage type's own signedness) would wrongly force this unsigned
        // too. See IRBuilder.cpp's own buildCompoundRhs() for the matching half of this fix.
        copy16("dx", "bc");
        copy16("bc", "ac");
        genNarrowDivMod(op == "%", (type.isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned);
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = (op == "&") ? "and" : (op == "|") ? "or" : "xor";
        emit("ld", "a,bc");
        emit(insn, "a,ac");
        emit("ld", "ac,a");
        emit("ld", "a,bc+1");
        emit(insn, "a,ac+1");
        emit("ld", "ac+1,a");
        return;
    }
    // "<<" or ">>"
    emit("ld", "a,ac+1");
    emit("ld", "lc,a");
    genNarrowShiftLoop(op == "<<", type.isUnsigned);
}

void STM8Codegen::genCompoundThroughPtr(const ir::Expr &e) {
    emit("ldw", "x,ptr");
    emit("pushw", "x");
    genExpr(*e.rhs);
    copy16("dx", "ac");
    emit("popw", "x");
    emit("ldw", "ptr,x");
    loadOperand(e.type);
    copy16("bc", "ac");
    copy16("ac", "dx");
    if (e.yieldOld) copy16("cx", "bc");
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
    narrowAcTo(e.type);
    emit("ldw", "x,ptr");
    storeOperand(e.type);
    if (e.yieldOld) copy16("ac", "cx");
}

void STM8Codegen::narrowAcTo(Type to) {
    if (widthOfType(to) != 1) return;
    if (to.isUnsigned) {
        emit("clr", "ac");
    } else {
        emit("ld", "a,ac+1");
        genSignFillByte();
        emit("ld", "ac,a");
    }
}

void STM8Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    if (op == "==") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/true);
    if (op == "!=") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/false);
    if (op == "<") return emitLessCompare(lhs, rhs, /*invert=*/false, isUnsigned);
    if (op == ">") return emitLessCompare(rhs, lhs, /*invert=*/false, isUnsigned);
    if (op == "<=") return emitLessCompare(rhs, lhs, /*invert=*/true, isUnsigned);
    if (op == ">=") return emitLessCompare(lhs, rhs, /*invert=*/true, isUnsigned);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

void STM8Codegen::emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual) {
    genExpr(lhs);
    emit("ldw", "x,ac");
    emit("pushw", "x");
    genExpr(rhs);
    emit("popw", "x");
    emit("cpw", "x,ac");
    materializeFlag(wantEqual ? "jreq" : "jrne");
}

// CPW sets C/Z for an unsigned and N^V for a signed comparison, read by JRULT/JRUGE and
// JRSLT/JRSGE respectively.
void STM8Codegen::emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned) {
    genExpr(a);
    emit("ldw", "x,ac");
    emit("pushw", "x");
    genExpr(b);
    emit("popw", "x");
    emit("cpw", "x,ac");
    if (isUnsigned) {
        materializeFlag(invert ? "jruge" : "jrult");
    } else {
        materializeFlag(invert ? "jrsge" : "jrslt");
    }
}

void STM8Codegen::testTruthy(const ir::Expr &e) {
    if (!isWide(e.type)) {
        emit("ldw", "x,ac");
        emit("tnzw", "x");
        return;
    }
    int words = wordCountOf(e.type);
    popWideInto("a", words);
    auto bytes = wideBytesLsbFirst("a", words);
    emit("ld", "a," + bytes[0]);
    for (size_t k = 1; k < bytes.size(); k++) emit("or", "a," + bytes[k]);
}

void STM8Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    emitBranch("jreq", Lfalse);
    genExpr(rhs);
    testTruthy(rhs);
    emitBranch("jreq", Lfalse);
    emit("ldw", "x,#1");
    emit("jra", Ldone);
    emitLabel(Lfalse);
    emit("clrw", "x");
    emitLabel(Ldone);
    emit("ldw", "ac,x");
}

void STM8Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    emitBranch("jrne", Ltrue);
    genExpr(rhs);
    testTruthy(rhs);
    emitBranch("jrne", Ltrue);
    emit("clrw", "x");
    emit("jra", Ldone);
    emitLabel(Ltrue);
    emit("ldw", "x,#1");
    emitLabel(Ldone);
    emit("ldw", "ac,x");
}

void STM8Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testTruthy(rhs);
    materializeFlag("jreq");
}

std::optional<std::string> STM8Codegen::assembleInProcess(const std::string &asmText,
                                                          const std::string &format) const {
    if (format == "raw") return assembleSTM8(asmText);
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleSTM8Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> STM8Codegen::debugMap(const std::string &asmText, const std::string &format,
                                                 const std::string &sourcePath) const {
    (void)format;
    return assembleSTM8DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> STM8Codegen::debugMapPreLink(const std::string &asmText,
                                                        const std::string &sourcePath) const {
    return assembleSTM8DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

void STM8Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
