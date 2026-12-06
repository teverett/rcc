#include "SM83Codegen.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "SM83Assembler.h"
#include "SM83GameboyEntry.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}
}  // namespace

void SM83Codegen::declareTemp(const std::string &lbl) { trailer_.push_back(lbl + ": ram 2"); }

void SM83Codegen::declareGlobal(const ir::Slot *slot) {
    const std::string lbl = label(slot);
    if (!placesInRam(slot)) {
        emitGlobalData(slot, lbl);
        return;
    }
    int count = slot->arraySize > 0 ? slot->arraySize : 1;
    int bytes = std::max(1, count * widthOfType(slot->type));
    bool initialized = slot->arraySize > 0 ? std::any_of(slot->arrayInit.begin(), slot->arrayInit.end(),
                                                         [](const ir::ArrayInitElem &e) {
                                                             return e.isSymbol || e.value != 0;
                                                         })
                                           : !isAggregateValue(slot->type) && slot->hasInit && slot->initValue != 0;
    if (initialized) {
        emitGlobalData(slot, lbl + "__rom");
        ramInits_.emplace_back(lbl, lbl + "__rom", bytes);
    }
    trailer_.push_back(lbl + ": ram " + std::to_string(bytes) + "  ; " + slot->sourceName);
}

void SM83Codegen::emitGlobalData(const ir::Slot *slot, const std::string &lbl) {
    if (isAggregateValue(slot->type)) {
        // No struct/union initializer exists in this subset, so this
        // (whether a single aggregate or an array of them - checked
        // ahead of the plain-array branch below, since arraySize > 0
        // means an element count here, not a scalar array of
        // slot->type) is always zero-filled.
        int count = std::max(slot->arraySize, 1) * slot->type.structSize;
        declareArray(lbl, std::vector<ir::ArrayInitElem>(count), Type{BaseType::Char, false});
    } else if (slot->arraySize > 0) {
        declareArray(lbl, slot->arrayInit, slot->type);
    } else {
        long v = slot->hasInit ? slot->initValue : 0;
        int w = widthOfType(slot->type);
        if (w == 1) {
            trailer_.push_back(lbl + ": db " + std::to_string(static_cast<int>(static_cast<uint8_t>(v))) +
                                "  ; " + slot->sourceName);
        } else if (w == 2) {
            uint16_t v16 = static_cast<uint16_t>(v);
            trailer_.push_back(lbl + ": db " + std::to_string(v16 & 0xFF) + "  ; " + slot->sourceName);
            trailer_.push_back("db " + std::to_string((v16 >> 8) & 0xFF));
        } else {
            auto uv = static_cast<unsigned long>(v);
            std::ostringstream line;
            line << lbl << ": dw ";
            for (int i = 0; i < w / 2; i++) {
                if (i > 0) line << ", ";
                line << static_cast<uint16_t>((uv >> (16 * i)) & 0xFFFF);
            }
            line << "  ; " << slot->sourceName;
            trailer_.push_back(line.str());
        }
    }
}

// Copies each initialized RAM global's ROM image into place, one byte at a time: there's no
// LDIR on this chip (ED-prefixed on the Z80), so each copy is its own tiny loop using the
// auto-increment `[hli]` read to advance the ROM pointer and a plain `inc de` for the RAM one.
void SM83Codegen::emitRamInit(bool always) {
    if (ramInits_.empty() && !always) return;
    emitLabel(kSM83RamInitLabel);
    for (const auto &[ram, rom, bytes] : ramInits_) {
        std::string Lloop = newLabel(), Ldone = newLabel();
        emit("ld", "hl, " + rom);
        emit("ld", "de, " + ram);
        emit("ld", "bc, " + std::to_string(bytes));
        emitLabel(Lloop);
        emit("ld", "a, b");
        emit("or", "c");
        emit("jp", "z, " + Ldone);
        emit("ld", "a, [hli]");
        emit("ld", "[de], a");
        emit("inc", "de");
        emit("dec", "bc");
        emit("jp", Lloop);
        emitLabel(Ldone);
    }
    emit("ret");
    emitRaw("");
}

std::string SM83Codegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(e.value);
    return e.slot ? label(e.slot) : label(e.func);
}

void SM83Codegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType) {
    if (values.empty()) return;
    int w = widthOfType(elemType);
    const char *directive = w == 1 ? "db" : "dw";
    std::ostringstream line;
    line << lbl << ": " << directive << " ";
    bool first = true;
    for (const auto &e : values) {
        int words = w <= 2 ? 1 : w / 2;
        if (words > 1 && !e.isSymbol) {
            auto uv = static_cast<unsigned long>(e.value);
            for (int i = 0; i < words; i++) {
                if (!first) line << ", ";
                line << static_cast<uint16_t>((uv >> (16 * i)) & 0xFFFF);
                first = false;
            }
            continue;
        }
        if (!first) line << ", ";
        line << arrayElemText(e);
        first = false;
    }
    trailer_.push_back(line.str());
}

// `cell` may be a bare label or "label+N"; the high byte always lives at that same address plus
// one, so "+1" is appended directly to the text rather than threaded through as a number -
// consistent with how every other label-plus-offset address in this backend is spelled.
void SM83Codegen::loadPairFromCell(const std::string &pair, const std::string &cell) {
    char hi = pair[0], lo = pair[1];
    emit("ld", "a, [" + cell + "]");
    emit("ld", std::string(1, lo) + ", a");
    emit("ld", "a, [" + cell + "+1]");
    emit("ld", std::string(1, hi) + ", a");
}

void SM83Codegen::storePairToCell(const std::string &cell, const std::string &pair) {
    char hi = pair[0], lo = pair[1];
    emit("ld", std::string("a, ") + lo);
    emit("ld", "[" + cell + "], a");
    emit("ld", std::string("a, ") + hi);
    emit("ld", "[" + cell + "+1], a");
}

void SM83Codegen::emitAddHLDE(bool carryIn) {
    if (!carryIn) {
        emit("add", "hl, de");
        return;
    }
    emit("ld", "a, l");
    emit("adc", "a, e");
    emit("ld", "l, a");
    emit("ld", "a, h");
    emit("adc", "a, d");
    emit("ld", "h, a");
}

void SM83Codegen::emitSubHLDE(bool borrowIn) {
    emit("ld", "a, l");
    if (borrowIn) {
        emit("sbc", "a, e");
    } else {
        emit("sub", "e");
    }
    emit("ld", "l, a");
    emit("ld", "a, h");
    emit("sbc", "a, d");
    emit("ld", "h, a");
}

void SM83Codegen::emitWideCompareStep(bool isLowest, bool invert, const std::string &trueLabel,
                                       const std::string &falseLabel, const std::string &continueLabel) {
    emitSubHLDE(false);
    if (isLowest) {
        emit("jp", (invert ? std::string("nc") : std::string("c")) + ", " + trueLabel);
        emit("jp", falseLabel);
        return;
    }
    // Capture the borrow as a 0x00/0xFF byte in `c` before the zero test below (an `or`) resets
    // the flags: `sbc a,a` is X-X-carry for any X, so it always yields exactly that regardless of
    // what's currently in `a`.
    emit("sbc", "a, a");
    emit("ld", "c, a");
    emit("ld", "a, l");
    emit("or", "h");
    emit("jp", "z, " + continueLabel);
    emit("ld", "a, c");
    emit("or", "a");
    emit("jp", (invert ? std::string("z") : std::string("nz")) + ", " + trueLabel);
    emit("jp", falseLabel);
}

// Leaves `slot`'s effective address in HL, computed fresh from `fp` every time: `fp`'s value
// equals the address of the saved-caller-fp slot (genFunction()'s own prologue comment), exactly
// the role Z80's `ix` plays, so the frame-relative offset arithmetic is identical to
// Z80Codegen::loadFrameAddr() - only how `fp` itself gets into a register differs.
void SM83Codegen::loadFrameAddr(const ir::Slot *slot, long extraBytes) {
    loadPairFromCell("hl", "fp");
    long off = slot->kind == ir::SlotKind::Param ? (static_cast<long>(slot->frameOffset) + extraBytes)
               : slot->arraySize > 0 ? (-static_cast<long>(ir::localLowOffset(*slot, typeWidths())) + extraBytes)
                                     : (-(static_cast<long>(ir::localOffsetDescendingWide(*slot, typeWidths())) + extraBytes));
    uint16_t off16 = static_cast<uint16_t>(off);
    emit("ld", "de, " + std::to_string(off16));
    emit("add", "hl, de");
}

void SM83Codegen::readWordAt(const std::string &loReg, const std::string &hiReg) {
    emit("ld", loReg + ", m");
    emit("inc", "hl");
    emit("ld", hiReg + ", m");
}

void SM83Codegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        long base = static_cast<long>(i) * w;
        if (w == 1 && !elem.isSymbol) {
            loadFrameAddr(slot, base);
            emit("ld", "a, " + std::to_string(static_cast<int>(static_cast<uint8_t>(elem.value))));
            emit("ld", "m, a");
            continue;
        }
        if (elem.isSymbol || w <= 2) {
            loadFrameAddr(slot, base);
            emit("ld", "de, " + arrayElemText(elem));
            emit("ld", "m, e");
            emit("inc", "hl");
            emit("ld", "m, d");
            continue;
        }
        auto uv = static_cast<unsigned long>(elem.value);
        int words = w / 2;
        for (int j = 0; j < words; j++) {
            loadFrameAddr(slot, base + 2 * j);
            uint16_t wv = static_cast<uint16_t>((uv >> (16 * j)) & 0xFFFF);
            emit("ld", "de, " + std::to_string(wv));
            emit("ld", "m, e");
            emit("inc", "hl");
            emit("ld", "m, d");
        }
    }
}

void SM83Codegen::storeAcIndirect() {
    emit("ld", "a, [ac]");
    emit("ld", "m, a");
    emit("inc", "hl");
    emit("ld", "a, [ac+1]");
    emit("ld", "m, a");
}

void SM83Codegen::shiftOneBit(const std::string &lbl, bool isLeft) {
    loadPairFromCell("hl", lbl);
    emit("or", "a");
    if (isLeft) {
        emit("rl", "l");
        emit("rl", "h");
    } else {
        emit("rr", "h");
        emit("rr", "l");
    }
    storePairToCell(lbl, "hl");
}

int SM83Codegen::widthOfType(Type t) const { return widthOf(t, typeWidths()); }
bool SM83Codegen::isWide(Type t) const { return widthOfType(t) > 2; }
int SM83Codegen::wordCountOf(Type t) const { return widthOfType(t) / 2; }

void SM83Codegen::loadOperand(Type type) {
    if (widthOfType(type) == 1) {
        emit("ld", "a, m");
        emit("ld", "l, a");
        if (type.isUnsigned) {
            emit("ld", "h, 0");
        } else {
            emit("rla");
            emit("sbc", "a, a");
            emit("ld", "h, a");
        }
        storePairToCell("ac", "hl");
        return;
    }
    readWordAt("e", "d");
    storePair("ac", "de");
}

void SM83Codegen::storeOperand(Type type) {
    if (widthOfType(type) == 1) {
        emit("ld", "a, [ac]");
        emit("ld", "m, a");
        return;
    }
    storeAcIndirect();
}

void SM83Codegen::popWideInto(const char *role, int words) {
    for (int i = 0; i < words; i++) {
        emit("pop", "hl");
        storePairToCell(wideScratch(role, i), "hl");
    }
}

void SM83Codegen::pushWideFrom(const char *role, int words) {
    for (int i = words - 1; i >= 0; i--) {
        loadPairFromCell("hl", wideScratch(role, i));
        emit("push", "hl");
    }
}

void SM83Codegen::genWideLoad(const ir::Slot *slot, int words) {
    for (int i = words - 1; i >= 0; i--) {
        if (slot->kind == ir::SlotKind::Global) {
            emit("ld", "hl, " + label(slot) + (i ? ("+" + std::to_string(2 * i)) : ""));
        } else {
            loadFrameAddr(slot, 2 * i);
        }
        emit("ld", "c, m");
        emit("inc", "hl");
        emit("ld", "b, m");
        emit("push", "bc");
    }
}

void SM83Codegen::genWideLoadLiteral(long value, int words) {
    auto uv = static_cast<unsigned long>(value);
    for (int i = words - 1; i >= 0; i--) {
        uint16_t w = static_cast<uint16_t>((uv >> (16 * i)) & 0xFFFF);
        emit("ld", "hl, " + std::to_string(w));
        emit("push", "hl");
    }
}

void SM83Codegen::genWideStore(const ir::Slot *slot, int words) {
    for (int i = 0; i < words; i++) {
        emit("pop", "bc");
        if (slot->kind == ir::SlotKind::Global) {
            emit("ld", "hl, " + label(slot) + (i ? ("+" + std::to_string(2 * i)) : ""));
        } else {
            loadFrameAddr(slot, 2 * i);
        }
        emit("ld", "m, c");
        emit("inc", "hl");
        emit("ld", "m, b");
    }
}

void SM83Codegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch("a", i));
        loadPairFromCell("de", wideScratch("b", i));
        if (isAdd) {
            emitAddHLDE(/*carryIn=*/i != 0);
        } else {
            emitSubHLDE(/*borrowIn=*/i != 0);
        }
        storePairToCell(wideScratch("a", i), "hl");
    }
    pushWideFrom("a", words);
}

void SM83Codegen::genWideNegate(int words) {
    popWideInto("a", words);
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch("a", i));
        emit("ld", "a, l");
        emit("cpl");
        emit("ld", "l, a");
        emit("ld", "a, h");
        emit("cpl");
        emit("ld", "h, a");
        storePairToCell(wideScratch("a", i), "hl");
    }
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch("a", i));
        emit("ld", "de, " + std::to_string(i == 0 ? 1 : 0));
        emitAddHLDE(/*carryIn=*/i != 0);
        storePairToCell(wideScratch("a", i), "hl");
    }
    pushWideFrom("a", words);
}

void SM83Codegen::genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    const char *insn = op == "&" ? "and" : op == "|" ? "or" : "xor";
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch("a", i));
        loadPairFromCell("de", wideScratch("b", i));
        emit("ld", "a, l");
        emit(insn, "e");
        emit("ld", "l, a");
        emit("ld", "a, h");
        emit(insn, "d");
        emit("ld", "h, a");
        storePairToCell(wideScratch("a", i), "hl");
    }
    pushWideFrom("a", words);
}

void SM83Codegen::genWideEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    emit("ld", "hl, 0");
    storePairToCell("wacc", "hl");
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch("a", i));
        loadPairFromCell("de", wideScratch("b", i));
        emit("ld", "a, l");
        emit("xor", "e");
        emit("ld", "l, a");
        emit("ld", "a, h");
        emit("xor", "d");
        emit("ld", "h, a");
        loadPairFromCell("de", "wacc");
        emit("ld", "a, l");
        emit("or", "e");
        emit("ld", "l, a");
        emit("ld", "a, h");
        emit("or", "d");
        emit("ld", "h, a");
        storePairToCell("wacc", "hl");
    }
    loadPairFromCell("hl", "wacc");
    emit("ld", "a, l");
    emit("or", "h");
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit("jp", (wantEqual ? std::string("z") : std::string("nz")) + ", " + Ltrue);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

void SM83Codegen::genWideLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned, int words) {
    genExpr(a);
    genExpr(b);
    popWideInto("b", words);
    popWideInto("a", words);
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    for (int i = words - 1; i >= 0; i--) {
        loadPairFromCell("hl", wideScratch("a", i));
        loadPairFromCell("de", wideScratch("b", i));
        if (i == words - 1 && !isUnsigned) {
            emit("ld", "a, h");
            emit("xor", "0x80");
            emit("ld", "h, a");
            emit("ld", "a, d");
            emit("xor", "0x80");
            emit("ld", "d, a");
        }
        std::string Lcontinue = i == 0 ? "" : newLabel();
        emitWideCompareStep(/*isLowest=*/i == 0, invert, Ltrue, Lfalse, Lcontinue);
        if (i != 0) emitLabel(Lcontinue);
    }
    emitLabel(Lfalse);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

void SM83Codegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned,
                                  int words) {
    if (op == "==") return genWideEqualityCompare(lhs, rhs, /*wantEqual=*/true, words);
    if (op == "!=") return genWideEqualityCompare(lhs, rhs, /*wantEqual=*/false, words);
    if (op == "<") return genWideLessCompare(lhs, rhs, /*invert=*/false, isUnsigned, words);
    if (op == ">") return genWideLessCompare(rhs, lhs, /*invert=*/false, isUnsigned, words);
    if (op == "<=") return genWideLessCompare(rhs, lhs, /*invert=*/true, isUnsigned, words);
    if (op == ">=") return genWideLessCompare(lhs, rhs, /*invert=*/true, isUnsigned, words);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

void SM83Codegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words) {
    genExpr(lhs);
    genShiftCount(rhs);
    emit("ld", "a, [ac]");
    emit("ld", "b, a");
    popWideInto("a", words);
    std::vector<std::string> bytesMsbFirst;
    for (int i = words - 1; i >= 0; i--) {
        bytesMsbFirst.push_back(wideScratch("a", i) + "+1");
        bytesMsbFirst.push_back(wideScratch("a", i));
    }
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("ld", "a, b");
    emit("or", "a");
    emit("jp", "z, " + Ldone);
    if (isLeft) {
        emit("or", "a");
        for (size_t idx = bytesMsbFirst.size(); idx-- > 0;) {
            emit("ld", "a, [" + bytesMsbFirst[idx] + "]");
            emit("rl", "a");
            emit("ld", "[" + bytesMsbFirst[idx] + "], a");
        }
    } else {
        for (size_t idx = 0; idx < bytesMsbFirst.size(); idx++) {
            const char *instr = idx == 0 ? (isUnsigned ? "srl" : "sra") : "rr";
            emit("ld", "a, [" + bytesMsbFirst[idx] + "]");
            emit(instr, "a");
            emit("ld", "[" + bytesMsbFirst[idx] + "], a");
        }
    }
    emit("dec", "b");
    emit("jp", Lloop);
    emitLabel(Ldone);
    pushWideFrom("a", words);
}

void SM83Codegen::genShiftCount(const ir::Expr &rhs) {
    genExpr(rhs);
    if (!isWide(rhs.type)) return;
    emit("pop", "hl");
    storePairToCell("ac", "hl");
    for (int i = 1; i < wordCountOf(rhs.type); i++) emit("pop", "hl");
}

void SM83Codegen::emitWideAddCells(const char *dst, const char *src, int words) {
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch(dst, i));
        loadPairFromCell("de", wideScratch(src, i));
        emitAddHLDE(/*carryIn=*/i != 0);
        storePairToCell(wideScratch(dst, i), "hl");
    }
}

void SM83Codegen::emitWideSubCells(const char *dst, const char *src, int words) {
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch(dst, i));
        loadPairFromCell("de", wideScratch(src, i));
        emitSubHLDE(/*borrowIn=*/i != 0);
        storePairToCell(wideScratch(dst, i), "hl");
    }
}

void SM83Codegen::emitWideRotateLeftCells(const char *role, int words) {
    for (int i = 0; i < words; i++) {
        for (const char *half : {"", "+1"}) {
            std::string cell = wideScratch(role, i) + half;
            emit("ld", "a, [" + cell + "]");
            emit("rl", "a");
            emit("ld", "[" + cell + "], a");
        }
    }
}

void SM83Codegen::emitWideShiftRightCells(const char *role, int words) {
    for (int i = words - 1; i >= 0; i--) {
        for (const char *half : {"+1", ""}) {
            std::string cell = wideScratch(role, i) + half;
            emit("ld", "a, [" + cell + "]");
            emit(i == words - 1 && std::string(half) == "+1" ? "srl" : "rr", "a");
            emit("ld", "[" + cell + "], a");
        }
    }
}

// cell group = 0 - cell group: HL is loaded with the literal 0 for each word (real registers,
// not a named cell), so emitSubHLDE() runs unchanged - it only ever looks at the current H/L and
// D/E contents, never how they got there.
void SM83Codegen::emitWideNegateCells(const char *role, int words) {
    for (int i = 0; i < words; i++) {
        emit("ld", "hl, 0");
        loadPairFromCell("de", wideScratch(role, i));
        emitSubHLDE(/*borrowIn=*/i != 0);
        storePairToCell(wideScratch(role, i), "hl");
    }
}

void SM83Codegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    emit("ld", "hl, 0");
    for (int i = 0; i < words; i++) storePairToCell(wideScratch("r", i), "hl");
    emit("ld", "b, " + std::to_string(16 * words));
    std::string Lloop = newLabel(), Lskip = newLabel();
    emitLabel(Lloop);
    emit("ld", "a, [" + wideScratch("b", 0) + "]");
    emit("and", "1");
    emit("jp", "z, " + Lskip);
    emitWideAddCells("r", "a", words);
    emitLabel(Lskip);
    emit("or", "a");  // clear carry - the add above may have left it set, and the rotate below must not inherit it
    emitWideRotateLeftCells("a", words);
    emitWideShiftRightCells("b", words);
    emit("dec", "b");
    emit("jp", "nz, " + Lloop);
    pushWideFrom("r", words);
}

void SM83Codegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned,
                                 int words) {
    genExpr(lhs);
    genExpr(rhs);
    popWideInto("b", words);
    popWideInto("a", words);
    std::string top = "+1]";
    if (!isUnsigned) {
        for (const auto &[role, flag] : {std::pair<const char *, const char *>{"a", "ptr"}, {"b", "ptr+1"}}) {
            std::string Lpos = newLabel(), Lstore = newLabel();
            emit("ld", "a, [" + wideScratch(role, words - 1) + top);
            emit("and", "128");
            emit("jp", "z, " + Lpos);
            emitWideNegateCells(role, words);
            emit("ld", "a, 1");
            emit("jp", Lstore);
            emitLabel(Lpos);
            emit("xor", "a");
            emitLabel(Lstore);
            emit("ld", "[" + std::string(flag) + "], a");
        }
    }
    emit("ld", "hl, 0");
    for (int i = 0; i < words; i++) storePairToCell(wideScratch("r", i), "hl");
    emit("ld", "b, " + std::to_string(16 * words));
    std::string Lloop = newLabel(), Lrestore = newLabel(), Lnext = newLabel();
    emitLabel(Lloop);
    emit("or", "a");  // clear carry before the rotate - a prior round's restoring add may have left it set
    emitWideRotateLeftCells("a", words);
    emitWideRotateLeftCells("r", words);
    emitWideSubCells("r", "b", words);
    emit("jp", "c, " + Lrestore);
    emit("ld", "a, [" + wideScratch("a", 0) + "]");
    emit("or", "1");
    emit("ld", "[" + wideScratch("a", 0) + "], a");
    emit("jp", Lnext);
    emitLabel(Lrestore);
    emitWideAddCells("r", "b", words);
    emitLabel(Lnext);
    emit("dec", "b");
    emit("jp", "nz, " + Lloop);
    if (!isUnsigned) {
        std::string Lquot = newLabel(), Lrem = newLabel();
        emit("ld", "a, [ptr]");
        emit("ld", "b, a");
        emit("ld", "a, [ptr+1]");
        emit("xor", "b");
        emit("jp", "z, " + Lquot);
        emitWideNegateCells("a", words);
        emitLabel(Lquot);
        emit("ld", "a, [ptr]");
        emit("or", "a");
        emit("jp", "z, " + Lrem);
        emitWideNegateCells("r", words);
        emitLabel(Lrem);
    }
    pushWideFrom(wantRemainder ? "r" : "a", words);
}

void SM83Codegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    if (!fromWide && !toWide) {
        genExpr(*e.lhs);
        if (widthOfType(to) == 1) {
            loadPairFromCell("hl", "ac");
            if (to.isUnsigned) {
                emit("ld", "h, 0");
            } else {
                emit("ld", "a, l");
                emit("rla");
                emit("sbc", "a, a");
                emit("ld", "h, a");
            }
            storePairToCell("ac", "hl");
        }
        return;
    }
    if (fromWide && !toWide) {
        int words = wordCountOf(from);
        genExpr(*e.lhs);
        popWideInto("a", words);
        loadPairFromCell("hl", wideScratch("a", 0));
        storePairToCell("ac", "hl");
        if (widthOfType(to) == 1) {
            if (to.isUnsigned) {
                emit("ld", "h, 0");
            } else {
                emit("ld", "a, l");
                emit("rla");
                emit("sbc", "a, a");
                emit("ld", "h, a");
            }
            storePairToCell("ac", "hl");
        }
        return;
    }
    if (!fromWide && toWide) {
        int toWords = wordCountOf(to);
        genExpr(*e.lhs);
        loadPairFromCell("hl", "ac");
        storePairToCell(wideScratch("a", 0), "hl");
        for (int i = 1; i < toWords; i++) {
            if (from.isUnsigned) {
                emit("ld", "hl, 0");
            } else {
                emit("ld", "a, h");
                emit("rla");
                emit("sbc", "a, a");
                emit("ld", "h, a");
                emit("ld", "l, a");
            }
            storePairToCell(wideScratch("a", i), "hl");
        }
        pushWideFrom("a", toWords);
        return;
    }
    int fromWords = wordCountOf(from);
    int toWords = wordCountOf(to);
    genExpr(*e.lhs);
    popWideInto("a", fromWords);
    if (toWords > fromWords) {
        loadPairFromCell("hl", wideScratch("a", fromWords - 1));
        if (from.isUnsigned) {
            emit("ld", "hl, 0");
        } else {
            emit("ld", "a, h");
            emit("rla");
            emit("sbc", "a, a");
            emit("ld", "h, a");
            emit("ld", "l, a");
        }
        for (int i = fromWords; i < toWords; i++) storePairToCell(wideScratch("a", i), "hl");
    }
    pushWideFrom("a", toWords);
}

std::string SM83Codegen::generate(const ir::Program &prog, bool objectMode) {
    uint32_t origin = objectMode ? 0 : kGameboyCartridgeBase;
    emitRaw("org " + std::to_string(origin));
    emitRaw("");
    ramInits_.clear();
    if (!objectMode) {
        emitRaw("rambase " + std::to_string(kGameboyRamBase));
        emitVerbatim(sm83GameboyEntryAsm(std::string("    call ") + kSM83RamInitLabel + "\n"));
        emitRaw("");
    }

    if (!objectMode) {
        declareTemp("ac");
        declareTemp("_bc");
        declareTemp("cx");
        declareTemp("dx");
        declareTemp("ptr");
        declareTemp("fp");
        for (int i = 0; i < 4; i++) declareTemp(wideScratch("a", i));
        for (int i = 0; i < 4; i++) declareTemp(wideScratch("b", i));
        for (int i = 0; i < 4; i++) declareTemp(wideScratch("ret", i));
        for (int i = 0; i < 4; i++) declareTemp(wideScratch("r", i));
        declareTemp("wacc");
    }

    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> trailerRanges;

    for (const auto &fb : prog.functionBodies) {
        size_t fCodeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, fCodeStart, static_cast<size_t>(code_.tellp())});
    }

    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        if (slot->isExternal) continue;
        size_t gTrailerStart = trailer_.size();
        const std::string lbl = label(slot.get());
        if (debugMapEnabled_) debugSymbols_.push_back({lbl, /*isFunc=*/false});
        declareGlobal(slot.get());
        trailerRanges.push_back({slot->sourceFile, gTrailerStart, trailer_.size()});
    }
    emitRamInit(!objectMode);

    std::string codeStr = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);
    for (const auto &[file, s, e] : trailerRanges) {
        for (size_t i = s; i < e; i++) perFileAsm_[file] += trailer_[i] + "\n";
    }

    std::ostringstream out;
    out << code_.str();
    for (const auto &line : trailer_) out << line << "\n";
    return out.str();
}

std::map<std::string, std::string> SM83Codegen::perFileAsm() const { return perFileAsm_; }

// Every call gets its own frame anchored at the `fp` memory cell - see this class's own header
// comment for why there's no hardware frame-pointer register to use instead. On entry SP points
// at the return address CALL just pushed; the old `fp` is read a byte at a time and pushed (the
// same slot Z80's `push ix` saves), then `fp` is set to the address of that just-pushed word (`ld
// hl,0`/`add hl,sp` - there's no direct "HL=SP" move - mirrors `ix`'s own role exactly: `fp+0` is
// the saved caller `fp`, `fp+2` the return address, `fp+4+2*i` argument i). `frameReserveBytes_`
// bytes of locals are then carved out in one step, via `LD SP,HL` (0xF9, which 8080's `sphl` and
// this chip both have but the Z80 backend doesn't use) rather than Z80Codegen's one-byte-at-a-
// time `dec sp` loop.
void SM83Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    loadPairFromCell("hl", "fp");
    emit("push", "hl");
    emit("ld", "hl, 0");
    emit("add", "hl, sp");
    storePairToCell("fp", "hl");
    frameReserveBytes_ = fn.func->frameSize + (typeWidths().intUnits - 1);
    if (frameReserveBytes_ > 0) {
        emit("ld", "hl, " + std::to_string(static_cast<uint16_t>(-frameReserveBytes_)));
        emit("add", "hl, sp");
        emit("ld", "sp, hl");
    }

    genStmt(*fn.body);

    genFunctionEpilogue();
    emitRaw("");
}

// Undoes genFunction()'s prologue: `LD SP,HL` snaps SP back to this call's frame base (`fp`),
// dropping the locals' reserved region and anything else left on the stack; the saved caller `fp`
// is popped and restored a byte at a time; `ret` returns.
void SM83Codegen::genFunctionEpilogue() {
    loadPairFromCell("hl", "fp");
    emit("ld", "sp, hl");
    emit("pop", "hl");
    storePairToCell("fp", "hl");
    emit("ret");
}

void SM83Codegen::genStmt(const ir::Stmt &s) {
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
            emit("jp", "z, " + (s.elseStmt ? Lelse : Ldone));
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
            emit("jp", "z, " + Lend);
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
        case ir::StmtKind::Break: {
            emit("jp", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("jp", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                if (isWide(s.initOrReturnOrExpr->type)) {
                    int words = wordCountOf(s.initOrReturnOrExpr->type);
                    for (int i = 0; i < words; i++) {
                        emit("pop", "hl");
                        storePairToCell(wideScratch("ret", i), "hl");
                    }
                }
            }
            genFunctionEpilogue();
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                if (isWide(s.declSlot->type)) {
                    genExpr(*s.initOrReturnOrExpr);
                    genWideStore(s.declSlot, wordCountOf(s.declSlot->type));
                    return;
                }
                loadFrameAddr(s.declSlot);
                emit("push", "hl");
                genExpr(*s.initOrReturnOrExpr);
                emit("pop", "hl");
                storeOperand(s.declSlot->type);
            }
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            emit("__asmline", s.line);
            emitVerbatim(s.asmText);
            emit("__asmline", 0);
            return;
        }
        case ir::StmtKind::Label: {
            emitLabel(irLabel(s.labelId));
            return;
        }
        case ir::StmtKind::Goto: {
            emit("jp", irLabel(s.labelId));
            return;
        }
    }
}

void SM83Codegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                genWideLoadLiteral(e.intValue, wordCountOf(e.type));
                return;
            }
            uint16_t v16 = static_cast<uint16_t>(e.intValue);
            emit("ld", "hl, " + std::to_string(v16));
            storePairToCell("ac", "hl");
            return;
        }
        case ir::ExprKind::Var: {
            if (isWide(e.slot->type)) {
                genWideLoad(e.slot, wordCountOf(e.slot->type));
                return;
            }
            if (e.slot->kind == ir::SlotKind::Global) {
                emit("ld", "hl, " + label(e.slot));
            } else {
                loadFrameAddr(e.slot);
            }
            loadOperand(e.slot->type);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
                if (isWide(e.slot->type)) {
                    int words = wordCountOf(e.slot->type);
                    loadPairFromCell("hl", "ptr");
                    emit("push", "hl");
                    genExpr(*e.rhs);
                    popWideInto("b", words);
                    emit("pop", "hl");
                    storePairToCell("ptr", "hl");
                    genWideStoreAtPtr("b", words);
                    return;
                }
                loadPairFromCell("hl", "ptr");
                emit("push", "hl");
                genExpr(*e.rhs);
                emit("pop", "hl");
                storeOperand(e.slot->type);
                return;
            }
            if (isWide(e.slot->type)) {
                genExpr(*e.rhs);
                genWideStore(e.slot, wordCountOf(e.slot->type));
                return;
            }
            if (e.slot->kind == ir::SlotKind::Global) {
                genExpr(*e.rhs);
                emit("ld", "hl, " + label(e.slot));
                storeOperand(e.slot->type);
                return;
            }
            loadFrameAddr(e.slot);
            emit("push", "hl");
            genExpr(*e.rhs);
            emit("pop", "hl");
            storeOperand(e.slot->type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
            } else if (e.slot->kind == ir::SlotKind::Global) {
                emit("ld", "hl, " + label(e.slot));
                storePairToCell("ptr", "hl");
            } else {
                loadFrameAddr(e.slot);
                storePairToCell("ptr", "hl");
            }
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);
            copy16("ptr", "ac");
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testTruthy(*e.lhs);
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("jp", "z, " + Lelse);
            genExpr(*e.rhs);
            emit("jp", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            genExpr(*e.lhs);
            copy16("ptr", "ac");
            if (isWide(e.type)) {
                int words = wordCountOf(e.type);
                loadPairFromCell("hl", "ptr");
                emit("push", "hl");
                genExpr(*e.rhs);
                popWideInto("b", words);
                emit("pop", "hl");
                storePairToCell("ptr", "hl");
                genWideStoreAtPtr("b", words);
                return;
            }
            loadPairFromCell("hl", "ptr");
            emit("push", "hl");
            genExpr(*e.rhs);
            emit("pop", "hl");
            storeOperand(e.type);
            return;
        }
        case ir::ExprKind::Unary: {
            bool wide = isWide(e.rhs->type);
            if (e.op == "-") {
                genExpr(*e.rhs);
                if (wide) {
                    genWideNegate(wordCountOf(e.rhs->type));
                    return;
                }
                loadPairFromCell("hl", "ac");
                emit("xor", "a");
                emit("sub", "l");
                emit("ld", "l, a");
                emit("ld", "a, 0");
                emit("sbc", "a, h");
                emit("ld", "h, a");
                storePairToCell("ac", "hl");
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);
                copy16("ptr", "ac");
                if (isWide(e.type)) {
                    genWideLoadAtPtr(wordCountOf(e.type));
                    return;
                }
                loadPairFromCell("hl", "ptr");
                loadOperand(e.type);
            } else if (e.op == "~") {
                if (wide) {
                    genExpr(*e.rhs);
                    int words = wordCountOf(e.rhs->type);
                    popWideInto("a", words);
                    for (int i = 0; i < words; i++) {
                        loadPairFromCell("hl", wideScratch("a", i));
                        emit("ld", "a, l");
                        emit("cpl");
                        emit("ld", "l, a");
                        emit("ld", "a, h");
                        emit("cpl");
                        emit("ld", "h, a");
                        storePairToCell(wideScratch("a", i), "hl");
                    }
                    pushWideFrom("a", words);
                    return;
                }
                genExpr(*e.rhs);
                loadPairFromCell("hl", "ac");
                emit("ld", "a, l");
                emit("cpl");
                emit("ld", "l, a");
                emit("ld", "a, h");
                emit("cpl");
                emit("ld", "h, a");
                storePairToCell("ac", "hl");
            } else {
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            int totalWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    totalWords += wordCountOf(e.args[i]->type);
                } else {
                    loadPairFromCell("hl", "ac");
                    emit("push", "hl");
                    totalWords += 1;
                }
            }
            emit("call", label(e.func));
            for (int i = 0; i < totalWords; i++) emit("pop", "hl");
            if (isWide(e.type)) {
                int words = wordCountOf(e.type);
                for (int i = words - 1; i >= 0; i--) {
                    loadPairFromCell("hl", wideScratch("ret", i));
                    emit("push", "hl");
                }
            }
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same argument convention as the Call case above - every argument pushed first,
            // then the callee's own entry address evaluated LAST (into `ac`), since genExpr()
            // uses `ac` as its own working register and would otherwise clobber it before the
            // call.
            int totalWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    totalWords += wordCountOf(e.args[i]->type);
                } else {
                    loadPairFromCell("hl", "ac");
                    emit("push", "hl");
                    totalWords += 1;
                }
            }
            genExpr(*e.lhs);
            std::string Lret = newLabel();
            loadPairFromCell("hl", "ac");
            emit("ld", "de, " + Lret);
            emit("push", "de");
            emit("jp", "[hl]");
            emitLabel(Lret);
            for (int i = 0; i < totalWords; i++) emit("pop", "hl");
            if (isWide(e.type)) {
                int words = wordCountOf(e.type);
                for (int i = words - 1; i >= 0; i--) {
                    loadPairFromCell("hl", wideScratch("ret", i));
                    emit("push", "hl");
                }
            }
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            emit(e.op == "ion" ? "ei" : "di");
            return;
        }
        case ir::ExprKind::Convert: {
            genConvert(e);
            return;
        }
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

void SM83Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);
    loadPairFromCell("hl", "ac");
    storePairToCell("_bc", "hl");
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    for (int w = widthOfType(slot->type); w > 0; w >>= 1) {
        if (w & 1) {
            loadPairFromCell("hl", "ac");
            loadPairFromCell("de", "_bc");
            emit("add", "hl, de");
            storePairToCell("ac", "hl");
        }
        if (w >> 1) {
            loadPairFromCell("hl", "_bc");
            emit("add", "hl, hl");
            storePairToCell("_bc", "hl");
        }
    }
    loadPairFromCell("hl", "ac");
    storePairToCell("ptr", "hl");
    if (slot->arraySize > 0) {
        if (slot->kind == ir::SlotKind::Global) {
            emit("ld", "de, " + label(slot));
            loadPairFromCell("hl", "ptr");
            emit("add", "hl, de");
            storePairToCell("ptr", "hl");
        } else {
            loadFrameAddr(slot);
            loadPairFromCell("de", "ptr");
            emit("add", "hl, de");
            storePairToCell("ptr", "hl");
        }
        return;
    }
    if (slot->kind == ir::SlotKind::Global) {
        loadPair("de", label(slot));
    } else {
        loadFrameAddr(slot);
        readWordAt("e", "d");
    }
    loadPairFromCell("hl", "ptr");
    emit("add", "hl, de");
    storePairToCell("ptr", "hl");
}

void SM83Codegen::genWideLoadAtPtr(int words) {
    for (int i = words - 1; i >= 0; i--) {
        loadPairFromCell("hl", "ptr");
        if (i > 0) {
            emit("ld", "bc, " + std::to_string(2 * i));
            emit("add", "hl, bc");
        }
        emit("ld", "c, m");
        emit("inc", "hl");
        emit("ld", "b, m");
        emit("push", "bc");
    }
}

void SM83Codegen::genWideStoreAtPtr(const char *role, int words) {
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", "ptr");
        if (i > 0) {
            emit("ld", "de, " + std::to_string(2 * i));
            emit("add", "hl, de");
        }
        loadPairFromCell("bc", wideScratch(role, i));
        emit("ld", "m, c");
        emit("inc", "hl");
        emit("ld", "m, b");
    }
}

void SM83Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    if (isWide(e.slot->type)) {
        genWideLoadAtPtr(wordCountOf(e.slot->type));
        return;
    }
    loadPairFromCell("hl", "ptr");
    loadOperand(e.slot->type);
}

void SM83Codegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") {
        emit("add", "hl, de");
        storePairToCell("ac", "hl");
        return;
    }
    if (op == "-") {
        emitSubHLDE(/*borrowIn=*/false);
        storePairToCell("ac", "hl");
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = (op == "&") ? "and" : (op == "|") ? "or" : "xor";
        emit("ld", "a, l");
        emit(insn, "e");
        emit("ld", "l, a");
        emit("ld", "a, h");
        emit(insn, "d");
        emit("ld", "h, a");
        storePairToCell("ac", "hl");
        return;
    }
    if (op == "*") {
        storePairToCell("_bc", "hl");
        storePairToCell("dx", "de");
        emit("ld", "hl, 0");
        storePairToCell("ac", "hl");
        emit("ld", "b, 16");
        std::string Lloop = newLabel(), Ldone = newLabel(), Lskipadd = newLabel();
        emitLabel(Lloop);
        emit("ld", "a, b");
        emit("or", "a");
        emit("jp", "z, " + Ldone);
        emit("ld", "a, [dx]");
        emit("and", "1");
        emit("jp", "z, " + Lskipadd);
        loadPairFromCell("hl", "ac");
        loadPairFromCell("de", "_bc");
        emit("add", "hl, de");
        storePairToCell("ac", "hl");
        emitLabel(Lskipadd);
        shiftOneBit("_bc", /*isLeft=*/true);
        shiftOneBit("dx", /*isLeft=*/false);
        emit("dec", "b");
        emit("jp", Lloop);
        emitLabel(Ldone);
        return;
    }
    if (op == "<<" || op == ">>") {
        storePairToCell("_bc", "hl");
        emit("ld", "a, e");
        emit("ld", "b, a");
        std::string Lloop = newLabel(), Ldone = newLabel();
        emitLabel(Lloop);
        emit("ld", "a, b");
        emit("or", "a");
        emit("jp", "z, " + Ldone);
        if (op == "<<" || isUnsigned) {
            shiftOneBit("_bc", /*isLeft=*/op == "<<");
        } else {
            loadPairFromCell("hl", "_bc");
            emit("ld", "a, h");
            emit("sra", "a");
            emit("ld", "h, a");
            emit("rr", "l");
            storePairToCell("_bc", "hl");
        }
        emit("dec", "b");
        emit("jp", Lloop);
        emitLabel(Ldone);
        copy16("ac", "_bc");
        return;
    }
    // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
    // *narrower* unsigned type (e.g. `unsigned char`) promotes to plain signed `int` first, same
    // as a signed one, so the plain `isUnsigned` above (correct for `<<`/`>>`, which really does
    // want the storage type's own signedness) would wrongly force this unsigned too. See
    // IRBuilder.cpp's own buildCompoundRhs() for the matching half of this fix.
    storePairToCell("dx", "hl");
    storePairToCell("_bc", "de");
    emitDivMod(op == "%", (type.isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned);
}

void SM83Codegen::genCompoundThroughPtr(const ir::Expr &e) {
    loadPairFromCell("hl", "ptr");
    loadOperand(e.type);
    loadPairFromCell("hl", "ptr");
    emit("push", "hl");
    loadPairFromCell("hl", "ac");
    emit("push", "hl");
    genExpr(*e.rhs);
    loadPairFromCell("de", "ac");
    emit("pop", "hl");
    if (e.yieldOld) {
        emit("push", "hl");
    }
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
    narrowAcTo(e.type);
    if (e.yieldOld) {
        emit("pop", "hl");
        storePairToCell("cx", "hl");
        emit("pop", "hl");
        storeOperand(e.type);
        loadPairFromCell("hl", "cx");
        storePairToCell("ac", "hl");
    } else {
        emit("pop", "hl");
        storeOperand(e.type);
    }
}

void SM83Codegen::narrowAcTo(Type to) {
    if (widthOfType(to) != 1) return;
    loadPairFromCell("hl", "ac");
    if (to.isUnsigned) {
        emit("ld", "h, 0");
    } else {
        emit("ld", "a, l");
        emit("rla");
        emit("sbc", "a, a");
        emit("ld", "h, a");
    }
    storePairToCell("ac", "hl");
}

void SM83Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        if (operand.slot->kind == ir::SlotKind::Global) {
            emit("ld", "hl, " + label(operand.slot));
            storePairToCell("ac", "hl");
        } else {
            loadFrameAddr(operand.slot);
            storePairToCell("ac", "hl");
        }
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        copy16("ac", "ptr");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("ld", "hl, " + label(operand.func));
        storePairToCell("ac", "hl");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void SM83Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    int words = wide ? wordCountOf(operandType) : 1;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAdd(*e.lhs, *e.rhs, op == "+", words);
            return;
        }
        genExpr(*e.lhs);
        loadPairFromCell("hl", "ac");
        emit("push", "hl");
        genExpr(*e.rhs);
        loadPairFromCell("de", "ac");
        emit("pop", "hl");
        if (op == "+") {
            emit("add", "hl, de");
        } else {
            emitSubHLDE(/*borrowIn=*/false);
        }
        storePairToCell("ac", "hl");
        return;
    }
    if (op == "*") {
        if (wide) {
            genWideMul(*e.lhs, *e.rhs, words);
        } else {
            genMul(*e.lhs, *e.rhs);
        }
        return;
    }
    if (op == "/" || op == "%") {
        if (wide) {
            genWideDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/op == "%", isUnsigned, words);
        } else {
            genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/op == "%", isUnsigned);
        }
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        if (wide) {
            genWideBitwise(*e.lhs, *e.rhs, op, words);
            return;
        }
        genExpr(*e.lhs);
        loadPairFromCell("hl", "ac");
        emit("push", "hl");
        genExpr(*e.rhs);
        loadPairFromCell("de", "ac");
        emit("pop", "hl");
        const char *insn = (op == "&") ? "and" : (op == "|") ? "or" : "xor";
        emit("ld", "a, l");
        emit(insn, "e");
        emit("ld", "l, a");
        emit("ld", "a, h");
        emit(insn, "d");
        emit("ld", "h, a");
        storePairToCell("ac", "hl");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned, words);
            return;
        }
        genShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
        return;
    }
    if (op == "&&") {
        genLogicalAnd(*e.lhs, *e.rhs);
        return;
    }
    if (op == "||") {
        genLogicalOr(*e.lhs, *e.rhs);
        return;
    }
    if (wide) {
        genWideCompare(op, *e.lhs, *e.rhs, isUnsigned, words);
        return;
    }
    genCompare(op, *e.lhs, *e.rhs, isUnsigned);
}

void SM83Codegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    loadPairFromCell("hl", "ac");
    emit("push", "hl");
    genShiftCount(rhs);
    emit("ld", "a, [ac]");
    emit("ld", "b, a");
    emit("pop", "hl");
    storePairToCell("_bc", "hl");
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("ld", "a, b");
    emit("or", "a");
    emit("jp", "z, " + Ldone);
    if (isLeft || isUnsigned) {
        shiftOneBit("_bc", isLeft);
    } else {
        loadPairFromCell("hl", "_bc");
        emit("ld", "a, h");
        emit("sra", "a");
        emit("ld", "h, a");
        emit("rr", "l");
        storePairToCell("_bc", "hl");
    }
    emit("dec", "b");
    emit("jp", Lloop);
    emitLabel(Ldone);
    copy16("ac", "_bc");
}

void SM83Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    loadPairFromCell("hl", "ac");
    emit("push", "hl");
    genExpr(rhs);
    emit("pop", "hl");
    storePairToCell("_bc", "hl");
    copy16("dx", "ac");
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("ld", "b, 16");
    std::string Lloop = newLabel(), Ldone = newLabel(), Lskipadd = newLabel();
    emitLabel(Lloop);
    emit("ld", "a, b");
    emit("or", "a");
    emit("jp", "z, " + Ldone);
    emit("ld", "a, [dx]");
    emit("and", "1");
    emit("jp", "z, " + Lskipadd);
    loadPairFromCell("hl", "ac");
    loadPairFromCell("de", "_bc");
    emit("add", "hl, de");
    storePairToCell("ac", "hl");
    emitLabel(Lskipadd);
    shiftOneBit("_bc", /*isLeft=*/true);
    shiftOneBit("dx", /*isLeft=*/false);
    emit("dec", "b");
    emit("jp", Lloop);
    emitLabel(Ldone);
}

void SM83Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    loadPairFromCell("hl", "ac");
    emit("push", "hl");
    genExpr(rhs);
    emit("pop", "hl");
    storePairToCell("dx", "hl");
    copy16("_bc", "ac");
    emitDivMod(wantRemainder, isUnsigned);
}

void SM83Codegen::emitDivMod(bool wantRemainder, bool isUnsigned) {
    auto isNeg = [&](const char *cell, const char *dst) {
        emit("ld", "a, [" + std::string(cell) + "+1]");
        emit("and", "128");
        std::string Lnonneg = newLabel(), Ldone = newLabel();
        emit("jp", "z, " + Lnonneg);
        emit("ld", "a, 1");
        emit("ld", "[" + std::string(dst) + "], a");
        emit("jp", Ldone);
        emitLabel(Lnonneg);
        emit("ld", "a, 0");
        emit("ld", "[" + std::string(dst) + "], a");
        emitLabel(Ldone);
    };
    auto negate16 = [&](const char *cell) {
        loadPairFromCell("hl", cell);
        emit("xor", "a");
        emit("sub", "l");
        emit("ld", "l, a");
        emit("ld", "a, 0");
        emit("sbc", "a, h");
        emit("ld", "h, a");
        storePairToCell(cell, "hl");
    };
    auto negateIf = [&](const char *flagCell, const char *cell) {
        emit("ld", "a, [" + std::string(flagCell) + "]");
        std::string Lskip = newLabel();
        emit("or", "a");
        emit("jp", "z, " + Lskip);
        negate16(cell);
        emitLabel(Lskip);
    };
    if (!isUnsigned) {
        isNeg("dx", "ptr");
        isNeg("_bc", "ptr+1");
        negateIf("ptr", "dx");
        negateIf("ptr+1", "_bc");
    }
    loadPairFromCell("de", "_bc");
    loadPairFromCell("hl", "dx");
    emit("ld", "bc, 0");
    std::string Lloop = newLabel(), Lrestore = newLabel();
    emitLabel(Lloop);
    emitSubHLDE(/*borrowIn=*/false);
    emit("jp", "c, " + Lrestore);
    emit("inc", "bc");
    emit("jp", Lloop);
    emitLabel(Lrestore);
    emit("add", "hl, de");
    storePairToCell("dx", "hl");
    storePairToCell("ac", "bc");
    if (!isUnsigned) {
        emit("ld", "a, [ptr]");
        emit("ld", "b, a");
        emit("ld", "a, [ptr+1]");
        emit("xor", "b");
        std::string Lskip = newLabel();
        emit("jp", "z, " + Lskip);
        negate16("ac");
        emitLabel(Lskip);
        negateIf("ptr", "dx");
    }
    if (wantRemainder) copy16("ac", "dx");
}

void SM83Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    if (op == "==") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/true);
    if (op == "!=") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/false);
    if (op == "<") return emitLessCompare(lhs, rhs, /*invert=*/false, isUnsigned);
    if (op == ">") return emitLessCompare(rhs, lhs, /*invert=*/false, isUnsigned);
    if (op == "<=") return emitLessCompare(rhs, lhs, /*invert=*/true, isUnsigned);
    if (op == ">=") return emitLessCompare(lhs, rhs, /*invert=*/true, isUnsigned);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// `==`/`!=`: a byte-wise XOR of the two halves, ORed together, is zero iff lhs == rhs - the usual
// replacement for a real 16-bit subtract-and-test-Z on a chip with no SBC HL,DE (see this class's
// own header comment).
void SM83Codegen::emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual) {
    genExpr(lhs);
    loadPairFromCell("hl", "ac");
    emit("push", "hl");
    genExpr(rhs);
    loadPairFromCell("de", "ac");
    emit("pop", "hl");
    emit("ld", "a, l");
    emit("xor", "e");
    emit("ld", "l, a");
    emit("ld", "a, h");
    emit("xor", "d");
    emit("or", "l");
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit("jp", (wantEqual ? std::string("z") : std::string("nz")) + ", " + Ltrue);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

// Signed "a < b" via the sign-bias trick, same as the Z80/8080 backends; the actual 16-bit
// subtract is emitWideCompareStep()'s single-word (isLowest) shape.
void SM83Codegen::emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned) {
    genExpr(a);
    loadPairFromCell("hl", "ac");
    emit("push", "hl");
    genExpr(b);
    loadPairFromCell("de", "ac");
    emit("pop", "hl");
    if (!isUnsigned) {
        emit("ld", "a, h");
        emit("xor", "0x80");
        emit("ld", "h, a");
        emit("ld", "a, d");
        emit("xor", "0x80");
        emit("ld", "d, a");
    }
    std::string Ltrue = newLabel(), Ldone = newLabel(), Lfalse = newLabel();
    emitWideCompareStep(/*isLowest=*/true, invert, Ltrue, Lfalse, "");
    emitLabel(Lfalse);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

void SM83Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    emit("jp", "z, " + Lfalse);
    genExpr(rhs);
    testTruthy(rhs);
    emit("jp", "z, " + Lfalse);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Lfalse);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

void SM83Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    emit("jp", "nz, " + Ltrue);
    genExpr(rhs);
    testTruthy(rhs);
    emit("jp", "nz, " + Ltrue);
    emitLabel(Lfalse);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

void SM83Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testTruthy(rhs);
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit("jp", "z, " + Ltrue);
    emit("ld", "hl, 0");
    storePairToCell("ac", "hl");
    emit("jp", Ldone);
    emitLabel(Ltrue);
    emit("ld", "hl, 1");
    storePairToCell("ac", "hl");
    emitLabel(Ldone);
}

void SM83Codegen::testTruthy(const ir::Expr &e) {
    if (!isWide(e.type)) {
        loadPairFromCell("hl", "ac");
        emit("ld", "a, l");
        emit("or", "h");
        return;
    }
    int words = wordCountOf(e.type);
    popWideInto("a", words);
    emit("ld", "a, 0");
    for (int i = 0; i < words; i++) {
        loadPairFromCell("hl", wideScratch("a", i));
        emit("or", "l");
        emit("or", "h");
    }
}

std::optional<std::string> SM83Codegen::assembleInProcess(const std::string &asmText,
                                                            const std::string &format) const {
    if (format == "raw") return assembleSM83(asmText);
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleSM83Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> SM83Codegen::debugMap(const std::string &asmText, const std::string &format,
                                                   const std::string &sourcePath) const {
    if (format != "raw") return std::nullopt;
    return assembleSM83DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> SM83Codegen::debugMapPreLink(const std::string &asmText,
                                                          const std::string &sourcePath) const {
    return assembleSM83DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

void SM83Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
