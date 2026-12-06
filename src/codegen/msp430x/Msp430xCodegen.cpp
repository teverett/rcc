#include "Msp430xCodegen.h"

#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "Msp430xAssembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Where the whole program loads and starts executing. Chosen above the real reset/interrupt
// vector table a genuine MSP430 part would have at the very top of its address space (not
// modeled here - see docs/platforms.md's own msp430x section).
constexpr uint32_t kBaseAddress = 0x1000;

// Where SP is set before calling main(), comfortably above the loaded program and its data.
constexpr uint32_t kInitialSp = 0xE000;
}  // namespace

std::string Msp430xCodegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(static_cast<int>(static_cast<uint16_t>(e.value)));
    return e.slot ? label(e.slot) : label(e.func);
}

void Msp430xCodegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType) {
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

void Msp430xCodegen::safeBranch(const std::string &branchMnemonic, const std::string &targetIfTaken,
                                 const std::string &targetIfNot) {
    std::string Lnear = newLabel();
    emit(branchMnemonic, Lnear);
    emit("br", targetIfNot);
    emitLabel(Lnear);
    emit("br", targetIfTaken);
}

// Shift-add 16x16->16 multiply (truncated low word - identical for signed/unsigned) and a
// restoring binary long division, wrapped for signed operands. r9-r12 are scratch, never live
// across any call this codegen itself emits (see Msp430xCodegen.h's own class comment).
void Msp430xCodegen::emitRuntimeHelpers() {
    emitRaw("");
    emitLabel("msp430x_mul16");
    emit("mov", "r5,r9");
    emit("mov", "#0,r5");
    emit("mov", "#16,r10");
    emitLabel("__mul16_loop");
    emit("bit", "#1,r9");
    emit("jz", "__mul16_skip");
    emit("add", "r4,r5");
    emitLabel("__mul16_skip");
    emit("rla", "r4");
    emit("rra", "r9");
    emit("dec", "r10");
    emit("jnz", "__mul16_loop");
    emit("mov", "r5,r4");
    emit("ret");
    emitRaw("");
    emitLabel("msp430x_udiv16");
    emit("mov", "r5,r9");
    emit("mov", "#0,r5");
    emit("mov", "#16,r10");
    emitLabel("__udiv16_loop");
    emit("rla", "r4");
    emit("rlc", "r5");
    emit("cmp", "r9,r5");
    emit("jnc", "__udiv16_next");
    emit("sub", "r9,r5");
    emit("bis", "#1,r4");
    emitLabel("__udiv16_next");
    emit("dec", "r10");
    emit("jnz", "__udiv16_loop");
    emit("ret");
    emitRaw("");
    emitLabel("msp430x_sdiv16");
    emit("mov", "#0,r11");
    emit("mov", "#0,r12");
    emit("tst", "r4");
    emit("jn", "__sdiv16_negdividend");
    emitLabel("__sdiv16_dividendok");
    emit("tst", "r5");
    emit("jn", "__sdiv16_negdivisor");
    emitLabel("__sdiv16_divisorok");
    emit("call", "#msp430x_udiv16");
    emit("tst", "r11");
    emit("jz", "__sdiv16_qok");
    emit("inv", "r4");
    emit("add", "#1,r4");
    emitLabel("__sdiv16_qok");
    emit("tst", "r12");
    emit("jz", "__sdiv16_done");
    emit("inv", "r5");
    emit("add", "#1,r5");
    emitLabel("__sdiv16_done");
    emit("ret");
    emitLabel("__sdiv16_negdividend");
    emit("inv", "r4");
    emit("add", "#1,r4");
    emit("xor", "#1,r11");
    emit("mov", "#1,r12");
    emit("br", "__sdiv16_dividendok");
    emitLabel("__sdiv16_negdivisor");
    emit("inv", "r5");
    emit("add", "#1,r5");
    emit("xor", "#1,r11");
    emit("br", "__sdiv16_divisorok");
    emitRaw("");
}

std::string Msp430xCodegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    emitRaw(cat("org ", (objectMode ? 0 : kBaseAddress)));
    emitRaw("");
    if (!objectMode) {
        emitLabel("_start");
        emit("mov", cat("#", kInitialSp, ",sp"));
        emit("call", "#" + label(mainFn));
        emitLabel("halt");
        emit("jmp", "halt");
        emitRaw("");
    }
    emitRuntimeHelpers();

    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> trailerRanges;

    for (const auto &fb : prog.functionBodies) {
        size_t fCodeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, fCodeStart, static_cast<size_t>(code_.tellp())});
    }

    size_t globalByteOffset = 0;
    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t gTrailerStart = trailer_.size();
        const std::string lbl = label(slot.get());
        int elemW = widthOfType(slot->type);
        size_t totalBytes = slot->arraySize > 0 ? static_cast<size_t>(slot->arraySize) * elemW
                                                  : static_cast<size_t>(elemW);
        if (elemW >= 2 && (globalByteOffset % 2) != 0) {
            trailer_.push_back("db 0  ; alignment padding");
            globalByteOffset += 1;
        }
        globalByteOffset += totalBytes;
        if (isAggregateValue(slot->type)) {
            // No struct/union initializer exists in this subset, so this
            // (whether a single aggregate or an array of them - checked
            // ahead of the plain-array branch below, since arraySize > 0
            // means an element count here, not a scalar array of
            // slot->type) is always zero-filled; `totalBytes` above
            // already accounts for the array case.
            declareArray(lbl, std::vector<ir::ArrayInitElem>(totalBytes), Type{BaseType::Char, false});
        } else if (slot->arraySize > 0) {
            declareArray(lbl, slot->arrayInit, slot->type);
        } else {
            long v = slot->hasInit ? slot->initValue : 0;
            int w = widthOfType(slot->type);
            if (w <= 2) {
                const char *directive = w == 1 ? "db" : "dw";
                trailer_.push_back(lbl + ": " + directive + " " +
                                    std::to_string(static_cast<int>(static_cast<uint16_t>(v))) + "  ; " +
                                    slot->sourceName);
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
        trailerRanges.push_back({slot->sourceFile, gTrailerStart, trailer_.size()});
    }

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

std::map<std::string, std::string> Msp430xCodegen::perFileAsm() const { return perFileAsm_; }

void Msp430xCodegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    push("r7");
    emit("mov", "sp,r7");
    if (fn.func->frameSize > 0) emit("sub", cat("#", fn.func->frameSize, ",sp"));
    genStmt(*fn.body);
    emit("mov", "r7,sp");
    pop("r7");
    emit("ret");
    emitRaw("");
}

void Msp430xCodegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            testTruthy(*s.cond);
            std::string Lthen = newLabel();
            std::string Lelse = s.elseStmt ? newLabel() : "";
            std::string Ldone = newLabel();
            safeBranch("jeq", s.elseStmt ? Lelse : Ldone, Lthen);
            emitLabel(Lthen);
            genStmt(*s.thenStmt);
            emit("br", Ldone);
            if (s.elseStmt) {
                emitLabel(Lelse);
                genStmt(*s.elseStmt);
            }
            emitLabel(Ldone);
            return;
        }
        case ir::StmtKind::While: {
            std::string Lstart = newLabel(), Lbody = newLabel(), Lend = newLabel();
            std::string Lcont = s.postStmt ? newLabel() : Lstart;
            emitLabel(Lstart);
            genExpr(*s.cond);
            testTruthy(*s.cond);
            safeBranch("jeq", Lend, Lbody);
            emitLabel(Lbody);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("br", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("br", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("br", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                if (isWide(s.initOrReturnOrExpr->type)) {
                    int words = wordCountOf(s.initOrReturnOrExpr->type);
                    for (int i = 0; i < words; i++) pop(cat("r", i + 4));
                }
            }
            emit("mov", "r7,sp");
            pop("r7");
            emit("ret");
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                if (isWide(s.declSlot->type)) {
                    genWideStore(s.declSlot, wordCountOf(s.declSlot->type));
                } else {
                    storeOperand(addr(s.declSlot), s.declSlot->type);
                }
            }
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            if (isWide(s.initOrReturnOrExpr->type)) {
                emit("add", cat("#", 2 * wordCountOf(s.initOrReturnOrExpr->type), ",sp"));
            }
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            emitRaw(cat("__asmline ", s.line));
            emitVerbatim(s.asmText);
            emitRaw("__asmline 0");
            return;
        }
        case ir::StmtKind::Label: {
            emitLabel(irLabel(s.labelId));
            return;
        }
        case ir::StmtKind::Goto: {
            emit("br", irLabel(s.labelId));
            return;
        }
    }
}

void Msp430xCodegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                genWideLoadLiteral(e.intValue, wordCountOf(e.type));
                return;
            }
            emit("mov", cat("#", static_cast<int>(static_cast<uint16_t>(e.intValue)), ",r4"));
            return;
        }
        case ir::ExprKind::Var: {
            if (isWide(e.slot->type)) {
                genWideLoad(e.slot, wordCountOf(e.slot->type));
                return;
            }
            loadOperand(operandOf(e.slot), e.slot->type);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
                push("r6");
                genExpr(*e.rhs);
                if (isWide(e.slot->type)) {
                    storeIndirect(e.slot->type);
                    return;
                }
                pop("r6");
                if (widthOfType(e.slot->type) == 1) {
                    emit("mov.b", "r4,0(r6)");
                } else {
                    emit("mov", "r4,0(r6)");
                }
                return;
            }
            if (isWide(e.slot->type)) {
                genExpr(*e.rhs);
                int words = wordCountOf(e.slot->type);
                for (int i = 0; i < words; i++) {
                    emit("mov", cat(2 * i, "(sp),r4"));
                    emit("mov", cat("r4,", wideWordOperand(e.slot, i)));
                }
                return;
            }
            genExpr(*e.rhs);
            storeOperand(operandOf(e.slot), e.slot->type);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            genExpr(*e.lhs);
            emit("mov", "r4,r6");
            push("r6");
            genExpr(*e.rhs);
            storeIndirect(e.type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
                genCompoundThroughR6(e);
                return;
            }
            std::string mem = operandOf(e.slot);
            genExpr(*e.rhs);
            emit("mov", "r4,r5");
            loadOperand(mem, e.type);
            if (e.yieldOld) push("r4");
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowR4To(e.type);
            storeOperand(mem, e.type);
            if (e.yieldOld) pop("r4");
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);
            emit("mov", "r4,r6");
            genCompoundThroughR6(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testTruthy(*e.lhs);
            std::string Lthen = newLabel();
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            safeBranch("jeq", Lelse, Lthen);
            emitLabel(Lthen);
            genExpr(*e.rhs);
            emit("br", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                genExpr(*e.rhs);
                if (isWide(e.rhs->type)) {
                    genWideNegate(wordCountOf(e.rhs->type));
                } else {
                    emit("inv", "r4");
                    emit("add", "#1,r4");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);
                emit("mov", "r4,r6");
                loadIndirect("r6", e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("inv", "r4");
                if (isWide(e.rhs->type)) {
                    for (int i = 1; i < wordCountOf(e.rhs->type); i++) emit("inv", cat(2 * i, "(sp)"));
                }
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
                    push("r4");
                    totalWords += 1;
                }
            }
            emit("call", "#" + label(e.func));
            if (totalWords > 0) emit("add", cat("#", 2 * totalWords, ",sp"));
            if (isWide(e.type)) {
                int words = wordCountOf(e.type);
                for (int i = words - 1; i >= 0; i--) {
                    push(cat("r", i + 4));
                }
            }
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same push convention as the Call case above. The callee's own address
            // (e.lhs) is evaluated LAST, after every argument, since genExpr() uses
            // r4 as its own working register and would otherwise clobber it before
            // the call.
            int totalWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    totalWords += wordCountOf(e.args[i]->type);
                } else {
                    push("r4");
                    totalWords += 1;
                }
            }
            genExpr(*e.lhs);
            emit("mov", "r4,r6");
            emit("call", "r6");
            if (totalWords > 0) emit("add", cat("#", 2 * totalWords, ",sp"));
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            (void)e;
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

std::string Msp430xCodegen::wideWordOperand(const ir::Slot *slot, int wordIndex) const {
    int off = 2 * wordIndex;
    if (slot->kind == ir::SlotKind::Global) {
        return off == 0 ? label(slot) : (label(slot) + "+" + std::to_string(off));
    }
    if (slot->kind == ir::SlotKind::Param) {
        return std::to_string(slot->frameOffset + off) + "(r7)";
    }
    return "-" + std::to_string(slot->frameOffset + off) + "(r7)";
}

// A `.B` load into a register always zero-extends to 16 bits on real MSP430 hardware; a
// signed `char` needs an explicit `sxt` afterward to restore the sign.
void Msp430xCodegen::loadOperand(const std::string &mem, Type type) {
    if (widthOfType(type) == 1) {
        emit("mov.b", cat(mem, ",r4"));
        if (!type.isUnsigned) emit("sxt", "r4");
    } else {
        emit("mov", cat(mem, ",r4"));
    }
}

void Msp430xCodegen::storeOperand(const std::string &mem, Type type) {
    if (widthOfType(type) == 1) {
        emit("mov.b", cat("r4,", mem));
    } else {
        emit("mov", cat("r4,", mem));
    }
}

void Msp430xCodegen::loadIndirect(const std::string &addrReg, Type type) {
    if (!isWide(type)) {
        loadOperand("0(" + addrReg + ")", type);
        return;
    }
    int words = wordCountOf(type);
    for (int i = words - 1; i >= 0; i--) {
        emit("mov", cat(2 * i, "(", addrReg, "),r4"));
        push("r4");
    }
}

void Msp430xCodegen::storeIndirect(Type type) {
    if (!isWide(type)) {
        pop("r6");
        storeOperand("0(r6)", type);
        return;
    }
    int words = wordCountOf(type);
    static const char *const tempRegs[] = {"r4", "r5", "r8", "r12"};
    for (int i = 0; i < words; i++) pop(tempRegs[i]);
    pop("r6");
    for (int i = 0; i < words; i++) emit("mov", cat(tempRegs[i], ",", 2 * i, "(r6)"));
    for (int i = words - 1; i >= 0; i--) push(tempRegs[i]);
}

void Msp430xCodegen::genWideLoad(const ir::Slot *slot, int words) {
    for (int i = words - 1; i >= 0; i--) {
        emit("mov", cat(wideWordOperand(slot, i), ",r4"));
        push("r4");
    }
}

void Msp430xCodegen::genWideLoadLiteral(long value, int words) {
    auto uv = static_cast<unsigned long>(value);
    for (int i = words - 1; i >= 0; i--) {
        int shiftedWord = static_cast<int>((uv >> (16 * i)) & 0xFFFF);
        emit("mov", cat("#", shiftedWord, ",r4"));
        push("r4");
    }
}

void Msp430xCodegen::genWideStore(const ir::Slot *slot, int words) {
    for (int i = 0; i < words; i++) {
        pop("r4");
        emit("mov", cat("r4,", wideWordOperand(slot, i)));
    }
}

// Word 0's `ADD`/`SUB` sets Carry for the next word's own `ADDC`/`SUBC` to fold in directly -
// real carry-/borrow-propagating hardware, no software carry-recovery dance needed (unlike a
// CPU without a two-operand add/subtract-with-carry).
void Msp430xCodegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words) {
    genExpr(lhs);
    genExpr(rhs);
    for (int i = 0; i < words; i++) {
        std::string rhsOperand = std::to_string(2 * i) + "(sp)";
        std::string lhsOperand = std::to_string(2 * words + 2 * i) + "(sp)";
        emit(i == 0 ? (isAdd ? "add" : "sub") : (isAdd ? "addc" : "subc"), cat(rhsOperand, ",", lhsOperand));
    }
    emit("add", cat("#", 2 * words, ",sp"));
}

void Msp430xCodegen::genWideNegate(int words) {
    for (int i = 0; i < words; i++) emit("inv", cat(2 * i, "(sp)"));
    emit("add", "#1,0(sp)");
    for (int i = 1; i < words; i++) emit("addc", cat("#0,", 2 * i, "(sp)"));
}

void Msp430xCodegen::genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words) {
    genExpr(lhs);
    genExpr(rhs);
    for (int i = 0; i < words; i++) {
        std::string rhsOperand = std::to_string(2 * i) + "(sp)";
        std::string lhsOperand = std::to_string(2 * words + 2 * i) + "(sp)";
        if (op == "&") {
            emit("and", cat(rhsOperand, ",", lhsOperand));
        } else if (op == "|") {
            emit("bis", cat(rhsOperand, ",", lhsOperand));
        } else {
            emit("mov", cat(rhsOperand, ",r4"));
            emit("xor", cat("r4,", lhsOperand));
        }
    }
    emit("add", cat("#", 2 * words, ",sp"));
}

void Msp430xCodegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned,
                                     int words) {
    genExpr(lhs);
    genExpr(rhs);
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "==" || op == "!=") {
        for (int i = words - 1; i >= 0; i--) {
            std::string lhsOperand = std::to_string(2 * words + 2 * i) + "(sp)";
            std::string rhsOperand = std::to_string(2 * i) + "(sp)";
            emit("cmp", cat(rhsOperand, ",", lhsOperand));
            std::string Lcontinue = newLabel();
            safeBranch("jeq", Lcontinue, (op == "==" ? Lfalse : Ltrue));
            emitLabel(Lcontinue);
        }
        emit("br", op == "==" ? Ltrue : Lfalse);
    } else {
        // `<=`/`>` reduce to `<`/`>=` at whichever word actually differs, since the MSP430's
        // own condition codes have no direct less-or-equal/greater-than test (see
        // Msp430xCodegen.h's own class comment) and equality has already been ruled out by
        // the time this fires.
        bool wantLtFamily = (op == "<" || op == "<=");
        for (int i = words - 1; i >= 0; i--) {
            std::string lhsOperand = std::to_string(2 * words + 2 * i) + "(sp)";
            std::string rhsOperand = std::to_string(2 * i) + "(sp)";
            emit("cmp", cat(rhsOperand, ",", lhsOperand));
            std::string Lcontinue = newLabel(), Ldiffer = newLabel();
            safeBranch("jeq", Lcontinue, Ldiffer);
            emitLabel(Ldiffer);
            bool wordSigned = (i == words - 1) && !isUnsigned;
            std::string decideM = wantLtFamily ? (wordSigned ? "jl" : "jnc") : (wordSigned ? "jge" : "jc");
            safeBranch(decideM, Ltrue, Lfalse);
            emitLabel(Lcontinue);
        }
        emit("br", Lfalse);
    }
    emitLabel(Lfalse);
    emit("mov", "#0,r4");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("mov", "#1,r4");
    emitLabel(Ldone);
    emit("add", cat("#", 4 * words, ",sp"));
}

void Msp430xCodegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words) {
    genExpr(lhs);
    push("r5");
    genExpr(rhs);
    emit("mov", "r4,0(sp)");
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("tst", "0(sp)");
    safeBranch("jeq", Ldone, Lbody);
    emitLabel(Lbody);
    if (isLeft) {
        for (int i = 0; i < words; i++) {
            std::string w = std::to_string(2 + 2 * i) + "(sp)";
            emit(i == 0 ? "rla" : "rlc", w);
        }
    } else {
        for (int i = words - 1; i >= 0; i--) {
            std::string w = std::to_string(2 + 2 * i) + "(sp)";
            if (i == words - 1) {
                if (isUnsigned) {
                    emit("clrc");
                    emit("rrc", w);
                } else {
                    emit("rra", w);
                }
            } else {
                emit("rrc", w);
            }
        }
    }
    emit("sub", "#1,0(sp)");
    emit("br", Lloop);
    emitLabel(Ldone);
    pop("r5");
}

// `msp430x_mul16`/`msp430x_udiv16`/`msp430x_sdiv16` only widen one native word to one (not
// `words` to `2*words`); a wide (`long`/`long long`) multiply/divide software routine isn't
// implemented, matching this project's own pdp11 backend (see docs/known-bugs.md) - there's
// no verified MSP430X simulator to check such a multi-word routine's correctness against.
void Msp430xCodegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int) {
    err(lhs.line, "multiplying two 'long'/'long long' values isn't supported on this target yet - "
                   "see Msp430xCodegen.cpp's own genWideMul() comment");
    (void)rhs;
}

void Msp430xCodegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool, bool, int) {
    err(lhs.line, "dividing two 'long'/'long long' values isn't supported on this target yet - "
                   "see Msp430xCodegen.cpp's own genWideDivMod() comment");
    (void)rhs;
}

void Msp430xCodegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    if (!fromWide && !toWide) {
        genExpr(*e.lhs);
        narrowR4To(to);
        return;
    }
    if (fromWide && !toWide) {
        int words = wordCountOf(from);
        genExpr(*e.lhs);
        emit("mov", "0(sp),r4");
        emit("add", cat("#", 2 * words, ",sp"));
        narrowR4To(to);
        return;
    }
    if (!fromWide && toWide) {
        int toWords = wordCountOf(to);
        genExpr(*e.lhs);
        emit("mov", "r4,r5");
        if (from.isUnsigned) {
            emit("mov", "#0,r4");
        } else {
            emit("sxt", "r4");
        }
        for (int i = 1; i < toWords; i++) push("r4");
        push("r5");
        return;
    }
    int fromWords = wordCountOf(from);
    int toWords = wordCountOf(to);
    genExpr(*e.lhs);
    if (toWords > fromWords) {
        emit("mov", cat(2 * (fromWords - 1), "(sp),r4"));
        emit("sxt", "r4");
        static const char *const tempRegs[] = {"r5", "r8", "r12"};
        for (int i = 0; i < fromWords; i++) pop(tempRegs[i]);
        for (int i = 0; i < toWords - fromWords; i++) push("r4");
        for (int i = fromWords - 1; i >= 0; i--) push(tempRegs[i]);
    } else if (toWords < fromWords) {
        emit("add", cat("#", 2 * (fromWords - toWords), ",sp"));
    }
}

// No-op unless `to` is a `char`.
void Msp430xCodegen::narrowR4To(Type to) {
    if (widthOfType(to) != 1) return;
    if (to.isUnsigned) {
        emit("bic", "#0xFF00,r4");
    } else {
        emit("mov.b", "r4,r4");  // narrow to the low byte, zero-extended
        emit("sxt", "r4");       // then restore the sign from bit 7
    }
}

int Msp430xCodegen::localArrayBase(const ir::Slot *slot) { return ir::localLowOffset(*slot, typeWidths()); }

void Msp430xCodegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);
    int shift = elemShift(slot->type);
    if (shift >= 0) {
        for (int i = 0; i < shift; i++) emit("rla", "r4");
    } else {
        // r4 *= widthOf(slot->type), via the software multiply helper (its own entry
        // convention: r4, r5 in, truncated r4 out) - a non-power-of-two element width (e.g. a
        // packed struct's) has no shift-based scaling.
        emit("mov", "r4,r5");
        emit("mov", cat("#", widthOfType(slot->type), ",r4"));
        emit("call", "#msp430x_mul16");
    }
    if (slot->arraySize > 0) {
        if (slot->kind == ir::SlotKind::Global) {
            emit("mov", cat("#", label(slot), ",r6"));
            emit("add", "r4,r6");
        } else {
            emit("mov", "r7,r6");
            emit("sub", cat("#", localArrayBase(slot), ",r6"));
            emit("add", "r4,r6");
        }
        return;
    }
    emit("mov", cat(operandOf(slot), ",r6"));
    emit("add", "r4,r6");
}

void Msp430xCodegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    if (isWide(e.slot->type)) {
        loadIndirect("r6", e.slot->type);
        return;
    }
    if (widthOfType(e.slot->type) == 1) {
        emit("mov.b", "0(r6),r4");
        if (!e.slot->type.isUnsigned) emit("sxt", "r4");
    } else {
        emit("mov", "0(r6),r4");
    }
}

void Msp430xCodegen::genLocalArrayInit(const ir::Slot *slot) {
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        if (elem.isSymbol) {
            emit("mov", cat("#", (elem.slot ? label(elem.slot) : label(elem.func)), ",r4"));
        } else {
            emit("mov", cat("#", static_cast<int>(static_cast<uint16_t>(elem.value)), ",r4"));
        }
        int elemW = widthOfType(slot->type);
        emit(elemW == 1 ? "mov.b" : "mov",
             cat("r4,", -(localArrayBase(slot) - elemW * static_cast<int>(i)), "(r7)"));
    }
}

void Msp430xCodegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        if (operand.slot->kind == ir::SlotKind::Global) {
            emit("mov", cat("#", label(operand.slot), ",r4"));
            return;
        }
        emit("mov", "r7,r4");
        if (operand.slot->kind == ir::SlotKind::Param) {
            emit("add", cat("#", operand.slot->frameOffset, ",r4"));
        } else {
            int below = ir::localOffsetDescendingWide(*operand.slot, typeWidths());
            emit("sub", cat("#", below, ",r4"));
        }
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("mov", "r6,r4");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("mov", cat("#", label(operand.func), ",r4"));
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

// Entry convention: r4 = old value, r5 = rhs value, both at `type`'s width/signedness.
void Msp430xCodegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") { emit("add", "r5,r4"); return; }
    if (op == "-") { emit("sub", "r5,r4"); return; }
    if (op == "*") { emit("call", "#msp430x_mul16"); return; }
    if (op == "&") { emit("and", "r5,r4"); return; }
    if (op == "|") { emit("bis", "r5,r4"); return; }
    if (op == "^") { emit("xor", "r5,r4"); return; }
    if (op == "<<" || op == ">>") {
        std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
        emitLabel(Lloop);
        emit("tst", "r5");
        safeBranch("jeq", Ldone, Lbody);
        emitLabel(Lbody);
        if (op == "<<") {
            emit("rla", "r4");
        } else if (isUnsigned) {
            emit("clrc");
            emit("rrc", "r4");
        } else {
            emit("rra", "r4");
        }
        emit("sub", "#1,r5");
        emit("br", Lloop);
        emitLabel(Ldone);
        return;
    }
    // "/" or "%": r4=dividend, r5=divisor already match the helper's own entry convention.
    // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
    // *narrower* unsigned type promotes to plain signed `int` first.
    isUnsigned = (isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned;
    if (isUnsigned) {
        emit("call", "#msp430x_udiv16");
    } else {
        emit("call", "#msp430x_sdiv16");
    }
    if (op == "%") emit("mov", "r5,r4");
}

void Msp430xCodegen::genCompoundThroughR6(const ir::Expr &e) {
    push("r6");
    genExpr(*e.rhs);
    push("r4");
    pop("r5");
    pop("r6");
    loadOperand("0(r6)", e.type);
    push("r6");
    if (e.yieldOld) push("r4");
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
    narrowR4To(e.type);
    if (e.yieldOld) {
        pop("r5");
        pop("r6");
        storeOperand("0(r6)", e.type);
        emit("mov", "r5,r4");
    } else {
        pop("r6");
        storeOperand("0(r6)", e.type);
    }
}

void Msp430xCodegen::genBinary(const ir::Expr &e) {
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
        push("r4");
        genExpr(*e.rhs);
        pop("r5");
        if (op == "+") {
            emit("add", "r5,r4");
        } else {
            emit("sub", "r4,r5");
            emit("mov", "r5,r4");
        }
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
        push("r4");
        genExpr(*e.rhs);
        pop("r5");
        if (op == "&") {
            emit("and", "r5,r4");
        } else if (op == "|") {
            emit("bis", "r5,r4");
        } else {
            emit("xor", "r5,r4");
        }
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

void Msp430xCodegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    push("r4");
    genExpr(rhs);
    emit("mov", "r4,r5");
    pop("r4");
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("tst", "r5");
    safeBranch("jeq", Ldone, Lbody);
    emitLabel(Lbody);
    if (isLeft) {
        emit("rla", "r4");
    } else if (isUnsigned) {
        emit("clrc");
        emit("rrc", "r4");
    } else {
        emit("rra", "r4");
    }
    emit("sub", "#1,r5");
    emit("br", Lloop);
    emitLabel(Ldone);
}

void Msp430xCodegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    push("r4");
    genExpr(rhs);
    emit("mov", "r4,r5");
    pop("r4");
    emit("call", "#msp430x_mul16");
}

void Msp430xCodegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    push("r4");
    genExpr(rhs);
    emit("mov", "r4,r5");
    pop("r4");
    if (isUnsigned) {
        emit("call", "#msp430x_udiv16");
    } else {
        emit("call", "#msp430x_sdiv16");
    }
    if (wantRemainder) emit("mov", "r5,r4");
}

void Msp430xCodegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    if (op == "==") return emitCompare(lhs, rhs, "jeq");
    if (op == "!=") return emitCompare(lhs, rhs, "jne");
    if (op == "<") return emitCompare(lhs, rhs, isUnsigned ? "jnc" : "jl");
    if (op == ">=") return emitCompare(lhs, rhs, isUnsigned ? "jc" : "jge");
    // `<=`/`>` have no direct MSP430 condition - see genWideCompare()'s own comment on the
    // same reduction (equality ruled out first, then `<=`≡`<` and `>`≡`>=`).
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel(), Ldiffer = newLabel();
    genExpr(lhs);
    push("r4");
    genExpr(rhs);
    pop("r5");
    emit("cmp", "r4,r5");
    bool wantLtFamily = (op == "<=");
    safeBranch("jeq", wantLtFamily ? Ltrue : Lfalse, Ldiffer);
    emitLabel(Ldiffer);
    std::string decideM = wantLtFamily ? (isUnsigned ? "jnc" : "jl") : (isUnsigned ? "jc" : "jge");
    safeBranch(decideM, Ltrue, Lfalse);
    emitLabel(Lfalse);
    emit("mov", "#0,r4");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("mov", "#1,r4");
    emitLabel(Ldone);
}

// `CMP src,dst` sets condition codes for `dst - src`, so `cmp r4,r5` (lhs popped into r5, rhs
// in r4) is directly `lhs - rhs`, with `branchIfTrue` applying with no further fixup.
void Msp430xCodegen::emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &branchIfTrue) {
    genExpr(lhs);
    push("r4");
    genExpr(rhs);
    pop("r5");
    emit("cmp", "r4,r5");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch(branchIfTrue, Ltrue, Lfalse);
    emitLabel(Lfalse);
    emit("mov", "#0,r4");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("mov", "#1,r4");
    emitLabel(Ldone);
}

void Msp430xCodegen::testTruthy(const ir::Expr &e) {
    if (!isWide(e.type)) {
        emit("tst", "r4");
        return;
    }
    int words = wordCountOf(e.type);
    emit("mov", "0(sp),r4");
    for (int i = 1; i < words; i++) emit("bis", cat(2 * i, "(sp),r4"));
    emit("add", cat("#", 2 * words, ",sp"));
    emit("tst", "r4");
}

void Msp430xCodegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    testTruthy(lhs);
    std::string Lfalse = newLabel(), Lcheck2 = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    safeBranch("jeq", Lfalse, Lcheck2);
    emitLabel(Lcheck2);
    genExpr(rhs);
    testTruthy(rhs);
    safeBranch("jeq", Lfalse, Ltrue);
    emitLabel(Ltrue);
    emit("mov", "#1,r4");
    emit("br", Ldone);
    emitLabel(Lfalse);
    emit("mov", "#0,r4");
    emitLabel(Ldone);
}

void Msp430xCodegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    testTruthy(lhs);
    std::string Ltrue = newLabel(), Lcheck2 = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch("jne", Ltrue, Lcheck2);
    emitLabel(Lcheck2);
    genExpr(rhs);
    testTruthy(rhs);
    safeBranch("jne", Ltrue, Lfalse);
    emitLabel(Lfalse);
    emit("mov", "#0,r4");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("mov", "#1,r4");
    emitLabel(Ldone);
}

void Msp430xCodegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testTruthy(rhs);
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch("jeq", Ltrue, Lfalse);
    emitLabel(Lfalse);
    emit("mov", "#0,r4");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("mov", "#1,r4");
    emitLabel(Ldone);
}

std::optional<std::string> Msp430xCodegen::assembleInProcess(const std::string &asmText,
                                                               const std::string &format) const {
    if (format == "raw") return assembleMsp430x(asmText);
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleMsp430xObject(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> Msp430xCodegen::debugMap(const std::string &asmText, const std::string &format,
                                                      const std::string &sourcePath) const {
    (void)format;
    return assembleMsp430xDebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> Msp430xCodegen::debugMapPreLink(const std::string &asmText,
                                                             const std::string &sourcePath) const {
    return assembleMsp430xDebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

void Msp430xCodegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
