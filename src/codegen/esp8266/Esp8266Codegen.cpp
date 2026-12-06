#include "Esp8266Codegen.h"

#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "Esp8266Assembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}
}  // namespace

void Esp8266Codegen::addImm(const std::string &dst, const std::string &src, int32_t v) {
    if (v >= -128 && v <= 127) {
        emit("addi", cat(dst, ",", src, ",", v));
        return;
    }
    loadImm32("s1", v);
    emit("add", cat(dst, ",", src, ",s1"));
}

std::string Esp8266Codegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(static_cast<int32_t>(static_cast<uint32_t>(e.value)));
    return e.slot ? label(e.slot) : label(e.func);
}

void Esp8266Codegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values,
                                   Type elemType) {
    if (values.empty()) return;
    int w = widthOfType(elemType);
    const char *directive = w == 1 ? "db" : w == 2 ? "dh" : "dw";
    std::ostringstream line;
    line << lbl << ": " << directive << " ";
    bool first = true;
    for (const auto &e : values) {
        if (w == 8 && !e.isSymbol) {
            auto v = static_cast<uint64_t>(e.value);
            if (!first) line << ", ";
            line << static_cast<uint32_t>(v) << ", " << static_cast<uint32_t>(v >> 32);
            first = false;
            continue;
        }
        if (!first) line << ", ";
        line << arrayElemText(e);
        first = false;
    }
    flashTemplates_.push_back(line.str());
}

void Esp8266Codegen::loadAddress(const std::string &reg, const std::string &lbl) {
    std::string slot = newLabel() + "LIT";
    litPool_.push_back(slot + ": dw " + lbl);
    emit("l32r", cat(reg, ",", slot));
}

// `movi` reaches every value in [-2048,2047] directly; anything wider goes through the literal
// pool (Xtensa has no `lui`-style wide-immediate instruction at all - see Esp8266Codegen.h).
void Esp8266Codegen::loadImm32(const std::string &reg, int32_t v) {
    if (v >= -2048 && v <= 2047) {
        emit("movi", cat(reg, ",", v));
        return;
    }
    std::string slot = newLabel() + "LIT";
    litPool_.push_back(slot + ": dw " + std::to_string(static_cast<uint32_t>(v)));
    emit("l32r", cat(reg, ",", slot));
}

void Esp8266Codegen::safeBranch(const std::string &branchMnemonic, const std::string &a, const std::string &b,
                                 const std::string &targetIfTaken, const std::string &targetIfNot) {
    std::string Lnear = newLabel();
    emit(branchMnemonic, cat(a, ",", b, ",", Lnear));
    emit("j", targetIfNot);
    emitLabel(Lnear);
    emit("j", targetIfTaken);
}

void Esp8266Codegen::safeBranchZ(const std::string &branchMnemonic, const std::string &a,
                                  const std::string &targetIfTaken, const std::string &targetIfNot) {
    std::string Lnear = newLabel();
    emit(branchMnemonic, cat(a, ",", Lnear));
    emit("j", targetIfNot);
    emitLabel(Lnear);
    emit("j", targetIfTaken);
}

void Esp8266Codegen::genUnsignedLess(const std::string &dst, const std::string &a, const std::string &b) {
    std::string Lt = newLabel(), Lf = newLabel(), Ld = newLabel();
    safeBranch("bltu", a, b, Lt, Lf);
    emitLabel(Lt);
    emit("movi", dst + ",1");
    emit("j", Ld);
    emitLabel(Lf);
    emit("movi", dst + ",0");
    emitLabel(Ld);
}

// A Param lives at fp+frameOffset; a Local's address is its lowest byte (ir::localLowOffset()).
void Esp8266Codegen::loadSlotAddr(const std::string &reg, const ir::Slot *slot) {
    if (slot->kind == ir::SlotKind::Global) {
        loadAddress(reg, label(slot));
        return;
    }
    int offset = slot->kind == ir::SlotKind::Param ? slot->frameOffset : -ir::localLowOffset(*slot, typeWidths());
    addImm(reg, "fp", offset);
}

std::string Esp8266Codegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }

    // Every Global needs zeroing (C's "uninitialized global reads as zero") and, for the ones
    // with a nonzero scalar/array initializer (never a struct - this subset has no struct
    // initializer, same as every other backend here), a byte-by-byte copy from a flash-resident
    // template this object's own init routine carries. Under --link this routine isn't invoked
    // yet (see docs/known-bugs.md) - only the single-file, non-object-mode `_start` below calls
    // it, exactly the way every test and the example program run.
    std::vector<const ir::Slot *> globals;
    for (const auto &slot : prog.slots) {
        if (slot->kind == ir::SlotKind::Global && !slot->isExternal) globals.push_back(slot.get());
    }
    std::string initFnName = globals.empty() ? "" : kEsp8266InitPrefix + globals.front()->sourceName;

    if (!objectMode) {
        emitRaw("align 4");
        emitLabel("_start");
        loadImm32("sp", static_cast<int32_t>(kEsp8266InitialSP));
        if (!globals.empty()) emit("call0", initFnName);
        emit("call0", label(mainFn));
        emitLabel("halt");
        emit("j", "halt");
        emitRaw("");
    }

    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> trailerRanges;

    for (const auto &fb : prog.functionBodies) {
        size_t fCodeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, fCodeStart, static_cast<size_t>(code_.tellp())});
    }

    // The global-initializer routine: zero every global's RAM reservation, then copy each
    // nonzero initializer's bytes in from its own flash template.
    if (!globals.empty()) {
        size_t fCodeStart = static_cast<size_t>(code_.tellp());
        emitRaw("align 4");
        emitLabel(initFnName);
        for (const ir::Slot *slot : globals) {
            int elemW = widthOfType(slot->type);
            size_t totalBytes = slot->arraySize > 0 ? static_cast<size_t>(slot->arraySize) * elemW
                                 : isAggregateValue(slot->type) ? static_cast<size_t>(slot->type.structSize)
                                                              : static_cast<size_t>(elemW);
            const std::string lbl = label(slot);

            // Zero this global's whole reservation first.
            loadAddress("t0", lbl);
            loadImm32("t1", static_cast<int32_t>(totalBytes));
            emit("movi", "t2,0");
            std::string Lz = newLabel(), Lzd = newLabel();
            emitLabel(Lz);
            emit("beqz", cat("t1,", Lzd));
            emit("s8i", "t2,t0,0");
            emit("addi", "t0,t0,1");
            emit("addi", "t1,t1,-1");
            emit("j", Lz);
            emitLabel(Lzd);

            bool hasNonZeroInit = (slot->arraySize > 0 && !slot->arrayInit.empty()) ||
                                   (slot->arraySize == 0 && slot->hasInit && !isAggregateValue(slot->type));
            if (!hasNonZeroInit) continue;

            std::string templateLbl = lbl + "__init";
            if (slot->arraySize > 0) {
                declareArray(templateLbl, slot->arrayInit, slot->type);
            } else {
                long v = slot->initValue;
                int w = elemW;
                if (w == 8) {
                    auto uv = static_cast<uint64_t>(v);
                    flashTemplates_.push_back(templateLbl + ": dw " + std::to_string(static_cast<uint32_t>(uv)) +
                                               ", " + std::to_string(static_cast<uint32_t>(uv >> 32)));
                } else {
                    const char *directive = w == 1 ? "db" : w == 2 ? "dh" : "dw";
                    flashTemplates_.push_back(templateLbl + ": " + directive + " " +
                                               std::to_string(static_cast<int32_t>(static_cast<uint32_t>(v))));
                }
            }
            loadAddress("t0", templateLbl);
            loadAddress("t3", lbl);
            loadImm32("t1", static_cast<int32_t>(totalBytes));
            std::string Lc = newLabel(), Lcd = newLabel();
            emitLabel(Lc);
            emit("beqz", cat("t1,", Lcd));
            emit("l8ui", "t2,t0,0");
            emit("s8i", "t2,t3,0");
            emit("addi", "t0,t0,1");
            emit("addi", "t3,t3,1");
            emit("addi", "t1,t1,-1");
            emit("j", Lc);
            emitLabel(Lcd);
        }
        emit("ret");
        emitRaw("");
        codeRanges.push_back({globals.front()->sourceFile, fCodeStart, static_cast<size_t>(code_.tellp())});
    }

    // RAM reservations: every global lives in DRAM, reserved (never initialized in the image
    // itself - see this file's own header comment and the init routine above).
    for (const ir::Slot *slot : globals) {
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot), /*isFunc=*/false});
        int elemW = widthOfType(slot->type);
        size_t totalBytes = slot->arraySize > 0 ? static_cast<size_t>(slot->arraySize) * elemW
                             : isAggregateValue(slot->type) ? static_cast<size_t>(slot->type.structSize)
                                                          : static_cast<size_t>(elemW);
        size_t tStart = trailer_.size();
        trailer_.push_back(label(slot) + ": ram " + std::to_string(totalBytes) + "  ; " + slot->sourceName);
        trailerRanges.push_back({slot->sourceFile, tStart, trailer_.size()});
    }

    std::string codeStr = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);
    for (const auto &[file, s, e] : trailerRanges) {
        for (size_t i = s; i < e; i++) perFileAsm_[file] += trailer_[i] + "\n";
    }

    std::ostringstream out;
    out << "org " << (objectMode ? 0 : static_cast<int64_t>(kEsp8266IRamBase)) << "\n\n";
    // `raw`'s own whole-program convention (every target in this project) enters at the
    // image's very first byte; a jump over the literal pool keeps that true despite `l32r`'s
    // own backward-only literal placement (see Esp8266Assembler.h) putting the pool before any
    // code that reads it, including this object's own first instruction.
    out << "    j __esp8266_past_pool\n";
    out << "align 4\n";
    for (const auto &line : litPool_) out << line << "\n";
    for (const auto &line : flashTemplates_) out << line << "\n";
    out << "align 4\n";
    out << "__esp8266_past_pool:\n";
    out << code_.str();
    if (!trailer_.empty()) {
        out << "ramorg " << kEsp8266DRamBase << "\n";
        for (const auto &line : trailer_) out << line << "\n";
    }
    return out.str();
}

std::map<std::string, std::string> Esp8266Codegen::perFileAsm() const { return perFileAsm_; }

void Esp8266Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitRaw("align 4");
    emitLabel(label(fn.func));
    emit("addi", "sp,sp,-4");
    emit("s32i", "ra,sp,0");
    emit("addi", "sp,sp,-4");
    emit("s32i", "fp,sp,0");
    emit("mov", "fp,sp");
    if (fn.func->frameSize > 0) addImm("sp", "sp", -fn.func->frameSize);

    genStmt(*fn.body);

    genEpilogue();
    emitRaw("");
}

void Esp8266Codegen::genEpilogue() {
    emit("mov", "sp,fp");
    emit("l32i", "s1,sp,0");
    emit("addi", "sp,sp,4");
    emit("l32i", "ra,sp,0");
    emit("addi", "sp,sp,4");
    emit("mov", "fp,s1");
    emit("ret");
}

void Esp8266Codegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            if (isWide(s.cond->type)) emit("or", "t0,t0,t1");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            std::string Lthen = newLabel();
            safeBranchZ("beqz", "t0", (s.elseStmt ? Lelse : Ldone), Lthen);
            emitLabel(Lthen);
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("j", Ldone);
                emitLabel(Lelse);
                genStmt(*s.elseStmt);
            }
            emitLabel(Ldone);
            return;
        }
        case ir::StmtKind::While: {
            std::string Lstart = newLabel();
            std::string Lend = newLabel();
            std::string Lcont = s.postStmt ? newLabel() : Lstart;
            emitLabel(Lstart);
            genExpr(*s.cond);
            if (isWide(s.cond->type)) emit("or", "t0,t0,t1");
            std::string Lbody = newLabel();
            safeBranchZ("beqz", "t0", Lend, Lbody);
            emitLabel(Lbody);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("j", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("j", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("j", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            genEpilogue();
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                loadSlotAddr("t2", s.declSlot);
                storeOperand("t2", s.declSlot->type);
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
            emitVerbatim(s.asmText);
            if (!s.asmText.empty() && s.asmText.back() != '\n') emitRaw("");
            return;
        }
        case ir::StmtKind::Label: {
            emitLabel(irLabel(s.labelId));
            return;
        }
        case ir::StmtKind::Goto: {
            emit("j", irLabel(s.labelId));
            return;
        }
    }
}

void Esp8266Codegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                auto v = static_cast<uint64_t>(e.intValue);
                loadImm32("t0", static_cast<int32_t>(static_cast<uint32_t>(v)));
                loadImm32("t1", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
                return;
            }
            loadImm32("t0", static_cast<int32_t>(static_cast<uint32_t>(e.intValue)));
            return;
        }
        case ir::ExprKind::Var: {
            loadSlotAddr("t2", e.slot);
            loadOperand("t2", e.slot->type);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
                emit("addi", "sp,sp,-4");
                emit("s32i", "t2,sp,0");
                genExpr(*e.rhs);
                emit("l32i", "t2,sp,0");
                emit("addi", "sp,sp,4");
                storeOperand("t2", e.slot->type);
                return;
            }
            genExpr(*e.rhs);
            loadSlotAddr("t2", e.slot);
            storeOperand("t2", e.slot->type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
                genCompoundThroughT2(e);
                return;
            }
            loadSlotAddr("t2", e.slot);
            genCompoundThroughT2(e);
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);
            emit("mov", "t2,t0");
            genCompoundThroughT2(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            if (isWide(e.lhs->type)) emit("or", "t0,t0,t1");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            std::string Lthen = newLabel();
            safeBranchZ("beqz", "t0", Lelse, Lthen);
            emitLabel(Lthen);
            genExpr(*e.rhs);
            emit("j", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            genExpr(*e.lhs);
            emit("addi", "sp,sp,-4");
            emit("s32i", "t0,sp,0");
            genExpr(*e.rhs);
            emit("l32i", "t2,sp,0");
            emit("addi", "sp,sp,4");
            storeOperand("t2", e.type);
            return;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                genExpr(*e.rhs);
                if (isWide(e.rhs->type)) {
                    genNegate64();
                } else {
                    emit("neg", "t0,t0");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);
                emit("mov", "t2,t0");
                loadOperand("t2", e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("movi", "s1,-1");
                emit("xor", "t0,t0,s1");
                if (isWide(e.rhs->type)) emit("xor", "t1,t1,s1");
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Convert: {
            genConvert(e);
            return;
        }
        case ir::ExprKind::Call: {
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("addi", "sp,sp,-8");
                    emit("s32i", "t0,sp,0");
                    emit("s32i", "t1,sp,4");
                    totalBytes += 8;
                } else {
                    emit("addi", "sp,sp,-4");
                    emit("s32i", "t0,sp,0");
                    totalBytes += 4;
                }
            }
            emit("call0", label(e.func));
            if (totalBytes > 0) addImm("sp", "sp", totalBytes);
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same stack-push convention as the Call case above - the callee's own entry
            // address is evaluated LAST, after every argument is already pushed, since
            // genExpr() uses t0/t1 as its own scratch and would otherwise clobber it.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("addi", "sp,sp,-8");
                    emit("s32i", "t0,sp,0");
                    emit("s32i", "t1,sp,4");
                    totalBytes += 8;
                } else {
                    emit("addi", "sp,sp,-4");
                    emit("s32i", "t0,sp,0");
                    totalBytes += 4;
                }
            }
            genExpr(*e.lhs);
            emit("mov", "t2,t0");
            emit("callx0", "t2");
            if (totalBytes > 0) addImm("sp", "sp", totalBytes);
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
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

void Esp8266Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);
    int shift = elemShift(slot->type);
    if (shift > 0) {
        emit("slli", cat("t0,t0,", shift));
    } else if (shift < 0) {
        loadImm32("t3", widthOfType(slot->type));
        emit("mull", "t0,t0,t3");
    }
    if (slot->arraySize > 0) {
        if (slot->kind == ir::SlotKind::Global) {
            loadAddress("t2", label(slot));
            emit("add", "t2,t2,t0");
        } else {
            loadSlotAddr("t2", slot);
            emit("add", "t2,t2,t0");
        }
    } else {
        loadSlotAddr("t1", slot);
        emit("l32i", "t1,t1,0");
        emit("add", "t2,t1,t0");
    }
}

void Esp8266Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadOperand("t2", e.slot->type);
}

void Esp8266Codegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        int offset = -ir::localLowOffset(*slot, typeWidths()) + w * static_cast<int>(i);
        if (w == 8 && !elem.isSymbol) {
            auto v = static_cast<uint64_t>(elem.value);
            loadImm32("t0", static_cast<int32_t>(static_cast<uint32_t>(v)));
            addImm("t2", "fp", offset);
            emit("s32i", "t0,t2,0");
            loadImm32("t0", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
            addImm("t2", "fp", offset + 4);
            emit("s32i", "t0,t2,0");
            continue;
        }
        if (elem.isSymbol) {
            loadAddress("t0", elem.slot ? label(elem.slot) : label(elem.func));
        } else {
            loadImm32("t0", static_cast<int32_t>(static_cast<uint32_t>(elem.value)));
        }
        addImm("t2", "fp", offset);
        if (w == 1) {
            emit("s8i", "t0,t2,0");
        } else if (w == 2) {
            emit("s16i", "t0,t2,0");
        } else {
            emit("s32i", "t0,t2,0");
        }
    }
}

void Esp8266Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        loadSlotAddr("t2", operand.slot);
        emit("mov", "t0,t2");
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("mov", "t0,t2");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        loadAddress("t2", label(operand.func));
        emit("mov", "t0,t2");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void Esp8266Codegen::loadOperand(const std::string &addrReg, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("l8ui", cat("t0,", addrReg, ",0"));
        if (!type.isUnsigned) {
            emit("slli", "t0,t0,24");
            emit("srai", "t0,t0,24");
        }
    } else if (w == 2) {
        emit((type.isUnsigned ? "l16ui" : "l16si"), cat("t0,", addrReg, ",0"));
    } else if (w == 4) {
        emit("l32i", cat("t0,", addrReg, ",0"));
    } else {
        emit("l32i", cat("t0,", addrReg, ",0"));
        emit("l32i", cat("t1,", addrReg, ",4"));
    }
}

void Esp8266Codegen::storeOperand(const std::string &addrReg, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("s8i", cat("t0,", addrReg, ",0"));
    } else if (w == 2) {
        emit("s16i", cat("t0,", addrReg, ",0"));
    } else if (w == 4) {
        emit("s32i", cat("t0,", addrReg, ",0"));
    } else {
        emit("s32i", cat("t0,", addrReg, ",0"));
        emit("s32i", cat("t1,", addrReg, ",4"));
    }
}

// `srli`'s own immediate field is only 4 bits (0-15 - unlike `srai`'s 0-31, see
// Esp8266Assembler.h), so a 24- or 16-bit logical shift-right can't use it at all; `extui`
// (0-31 shift, 1-16 bits, always zero-extending) reaches both widths directly in one
// instruction instead of `slli`+`srli`'s usual two-step.
void Esp8266Codegen::narrowT0To(Type to) {
    int w = widthOfType(to);
    if (w == 1) {
        if (to.isUnsigned) {
            emit("extui", "t0,t0,0,8");
        } else {
            emit("slli", "t0,t0,24");
            emit("srai", "t0,t0,24");
        }
    } else if (w == 2) {
        if (to.isUnsigned) {
            emit("extui", "t0,t0,0,16");
        } else {
            emit("slli", "t0,t0,16");
            emit("srai", "t0,t0,16");
        }
    }
}

void Esp8266Codegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    genExpr(*e.lhs);
    if (fromWide && !toWide) {
        narrowT0To(to);
    } else if (!fromWide && toWide) {
        if (from.isUnsigned) {
            emit("movi", "t1,0");
        } else {
            emit("srai", "t1,t0,31");
        }
    } else if (!fromWide && !toWide) {
        narrowT0To(to);
    }
}

// 64-bit add/sub: stash lhs on the stack while rhs evaluates, then ripple carry/borrow across
// the word pair - Xtensa has no carry flag and no SLTU, so the carry out of the low-word add is
// recovered via genUnsignedLess().
void Esp8266Codegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd) {
    genExpr(lhs);
    emit("addi", "sp,sp,-8");
    emit("s32i", "t0,sp,0");
    emit("s32i", "t1,sp,4");
    genExpr(rhs);
    emit("mov", "t3,t0");
    emit("mov", "t4,t1");
    emit("l32i", "t0,sp,0");
    emit("l32i", "t1,sp,4");
    emit("addi", "sp,sp,8");
    if (isAdd) {
        emit("add", "t5,t0,t3");
        genUnsignedLess("t6", "t5", "t0");
        emit("add", "t1,t1,t4");
        emit("add", "t1,t1,t6");
        emit("mov", "t0,t5");
    } else {
        genUnsignedLess("t6", "t0", "t3");
        emit("sub", "t5,t0,t3");
        emit("sub", "t1,t1,t4");
        emit("sub", "t1,t1,t6");
        emit("mov", "t0,t5");
    }
}

// 64x64->64 multiply by repeated shift-and-add (no MUL32_HIGH option on this core, so there's
// no single instruction for the full 64-bit product of two 32-bit halves - see
// docs/platforms.md): 64 iterations, each testing the multiplier's current low bit with `bbci`
// and conditionally adding the (64-bit, left-shifting) multiplicand into the running product.
void Esp8266Codegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("addi", "sp,sp,-8");
    emit("s32i", "t0,sp,0");
    emit("s32i", "t1,sp,4");
    genExpr(rhs);
    emit("addi", "sp,sp,-28");
    // [sp+0]=prod_lo,[4]=prod_hi,[8]=mcand_lo,[12]=mcand_hi,[16]=mplier_lo,[20]=mplier_hi,[24]=cnt
    emit("movi", "t2,0");
    emit("s32i", "t2,sp,0");
    emit("s32i", "t2,sp,4");
    emit("l32i", "t2,sp,28");  // lhs_lo (pushed before this -28 allocation)
    emit("s32i", "t2,sp,8");
    emit("l32i", "t2,sp,32");  // lhs_hi
    emit("s32i", "t2,sp,12");
    emit("s32i", "t0,sp,16");  // rhs_lo
    emit("s32i", "t1,sp,20");  // rhs_hi
    emit("movi", "t2,64");
    emit("s32i", "t2,sp,24");

    std::string Lloop = newLabel(), Ldone = newLabel(), Lskip = newLabel(), Lafter = newLabel();
    emitLabel(Lloop);
    emit("l32i", "t2,sp,24");
    emit("beqz", cat("t2,", Ldone));
    emit("addi", "t2,t2,-1");
    emit("s32i", "t2,sp,24");

    emit("l32i", "t0,sp,16");
    emit("bbci", cat("t0,0,", Lskip));
    // prod += mcand (64-bit add, in place)
    emit("l32i", "t0,sp,0");
    emit("l32i", "t3,sp,8");
    emit("add", "t5,t0,t3");
    genUnsignedLess("t6", "t5", "t0");
    emit("l32i", "t1,sp,4");
    emit("l32i", "t4,sp,12");
    emit("add", "t1,t1,t4");
    emit("add", "t1,t1,t6");
    emit("s32i", "t5,sp,0");
    emit("s32i", "t1,sp,4");
    emit("j", Lafter);
    emitLabel(Lskip);
    emitLabel(Lafter);

    // mcand <<= 1 (64-bit, drop bit 64)
    emit("l32i", "t0,sp,8");
    emit("extui", "t5,t0,31,1");
    emit("slli", "t0,t0,1");
    emit("s32i", "t0,sp,8");
    emit("l32i", "t1,sp,12");
    emit("slli", "t1,t1,1");
    emit("or", "t1,t1,t5");
    emit("s32i", "t1,sp,12");
    // mplier >>= 1 (unsigned, 64-bit)
    emit("l32i", "t1,sp,20");
    emit("slli", "t6,t1,31");
    emit("srli", "t1,t1,1");
    emit("s32i", "t1,sp,20");
    emit("l32i", "t0,sp,16");
    emit("srli", "t0,t0,1");
    emit("or", "t0,t0,t6");
    emit("s32i", "t0,sp,16");
    emit("j", Lloop);
    emitLabel(Ldone);

    emit("l32i", "t0,sp,0");
    emit("l32i", "t1,sp,4");
    emit("addi", "sp,sp,36");
}

void Esp8266Codegen::genNegate64() {
    emit("movi", "s1,-1");
    emit("xor", "t0,t0,s1");
    emit("xor", "t1,t1,s1");
    emit("addi", "t0,t0,1");
    std::string Lz = newLabel(), Lnz = newLabel(), Ld = newLabel();
    safeBranchZ("beqz", "t0", Lz, Lnz);
    emitLabel(Lnz);
    emit("movi", "t3,0");
    emit("j", Ld);
    emitLabel(Lz);
    emit("movi", "t3,1");
    emitLabel(Ld);
    emit("add", "t1,t1,t3");
}

// 64-bit software division (no DIV32 option on this core): bit-serial restoring division.
// Signed division operates on magnitudes, then restores the sign per C's truncating rule.
void Esp8266Codegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("addi", "sp,sp,-8");
    emit("s32i", "t1,sp,0");
    emit("s32i", "t0,sp,4");
    genExpr(rhs);
    emit("addi", "sp,sp,-8");
    emit("s32i", "t1,sp,0");
    emit("s32i", "t0,sp,4");
    divModCoreOnStack(isUnsigned);
    emit("l32i", "t0,sp," + std::to_string(wantRemainder ? 16 : 24));
    emit("l32i", "t1,sp," + std::to_string(wantRemainder ? 20 : 28));
    emit("addi", "sp,sp,52");
}

void Esp8266Codegen::divModCoreOnStack(bool isUnsigned) {
    emit("addi", "sp,sp,-36");
    // sp+0:n_lo,+4:n_hi,+8:d_lo,+12:d_hi,+16:r_lo,+20:r_hi,+24:q_lo,+28:q_hi,+32:cnt
    emit("l32i", "t0,sp,48");
    emit("s32i", "t0,sp,0");
    emit("l32i", "t0,sp,44");
    emit("s32i", "t0,sp,4");
    emit("l32i", "t0,sp,40");
    emit("s32i", "t0,sp,8");
    emit("l32i", "t0,sp,36");
    emit("s32i", "t0,sp,12");
    emit("movi", "t0,0");
    emit("s32i", "t0,sp,16");
    emit("s32i", "t0,sp,20");
    emit("s32i", "t0,sp,24");
    emit("s32i", "t0,sp,28");
    emit("movi", "t0,64");
    emit("s32i", "t0,sp,32");

    if (!isUnsigned) {
        emit("l32i", "t0,sp,4");
        emit("extui", "t0,t0,31,1");
        emit("s32i", "t0,sp,40");
        emit("l32i", "t0,sp,12");
        emit("extui", "t0,t0,31,1");
        emit("s32i", "t0,sp,44");
        std::string LskipNegN = newLabel(), LskipNegD = newLabel();
        emit("l32i", "t0,sp,40");
        emit("beqz", cat("t0,", LskipNegN));
        emit("l32i", "t0,sp,0");
        emit("l32i", "t1,sp,4");
        genNegate64();
        emit("s32i", "t0,sp,0");
        emit("s32i", "t1,sp,4");
        emitLabel(LskipNegN);
        emit("l32i", "t0,sp,44");
        emit("beqz", cat("t0,", LskipNegD));
        emit("l32i", "t0,sp,8");
        emit("l32i", "t1,sp,12");
        genNegate64();
        emit("s32i", "t0,sp,8");
        emit("s32i", "t1,sp,12");
        emitLabel(LskipNegD);
    }

    std::string Lloop = newLabel(), Ldone = newLabel();
    std::string LsubYes = newLabel(), LsubNo = newLabel(), LshiftQ = newLabel();
    emitLabel(Lloop);
    emit("l32i", "t0,sp,32");
    emit("beqz", cat("t0,", Ldone));
    emit("addi", "t0,t0,-1");
    emit("s32i", "t0,sp,32");

    emit("l32i", "t0,sp,4");
    emit("extui", "t0,t0,31,1");
    emit("mov", "t3,t0");
    emit("l32i", "t0,sp,0");
    emit("extui", "t0,t0,31,1");
    emit("mov", "t4,t0");
    emit("l32i", "t0,sp,0");
    emit("slli", "t0,t0,1");
    emit("s32i", "t0,sp,0");
    emit("l32i", "t0,sp,4");
    emit("slli", "t0,t0,1");
    emit("or", "t0,t0,t4");
    emit("s32i", "t0,sp,4");

    emit("l32i", "t0,sp,16");
    emit("extui", "t0,t0,31,1");
    emit("mov", "t5,t0");
    emit("l32i", "t0,sp,16");
    emit("slli", "t0,t0,1");
    emit("or", "t0,t0,t3");
    emit("s32i", "t0,sp,16");
    emit("l32i", "t0,sp,20");
    emit("slli", "t0,t0,1");
    emit("or", "t0,t0,t5");
    emit("s32i", "t0,sp,20");

    // if (r >= d) { r -= d; qbit=1 } else qbit=0 - r>=d tested hi-word-first.
    emit("l32i", "t0,sp,20");
    emit("l32i", "t1,sp,12");
    genUnsignedLess("t6", "t0", "t1");  // hi(r)<hi(d)
    std::string LhiEq = newLabel(), LcmpDone = newLabel();
    emit("beqz", cat("t6,", LhiEq));  // hi differ and r<d -> no subtract
    emit("j", LsubNo);
    emitLabel(LhiEq);
    // hi words could still differ with r>d, or be equal: compare properly.
    emit("l32i", "t0,sp,20");
    emit("l32i", "t1,sp,12");
    std::string LhiNotEq = newLabel();
    safeBranch("bne", "t0", "t1", LhiNotEq, LcmpDone);
    emitLabel(LhiNotEq);
    emit("j", LsubYes);  // hi(r) > hi(d) (since the earlier genUnsignedLess already ruled out <)
    emitLabel(LcmpDone);
    emit("l32i", "t0,sp,16");
    emit("l32i", "t1,sp,8");
    genUnsignedLess("t6", "t0", "t1");  // lo(r)<lo(d)
    emit("beqz", cat("t6,", LsubYes));
    emit("j", LsubNo);

    emitLabel(LsubYes);
    emit("l32i", "t0,sp,16");
    emit("l32i", "t1,sp,8");
    genUnsignedLess("t6", "t0", "t1");
    emit("sub", "t0,t0,t1");
    emit("s32i", "t0,sp,16");
    emit("l32i", "t0,sp,20");
    emit("l32i", "t1,sp,12");
    emit("sub", "t0,t0,t1");
    emit("sub", "t0,t0,t6");
    emit("s32i", "t0,sp,20");
    emit("movi", "t3,1");
    emit("j", LshiftQ);
    emitLabel(LsubNo);
    emit("movi", "t3,0");
    emitLabel(LshiftQ);

    emit("l32i", "t0,sp,24");
    emit("extui", "t0,t0,31,1");
    emit("mov", "t5,t0");
    emit("l32i", "t0,sp,24");
    emit("slli", "t0,t0,1");
    emit("or", "t0,t0,t3");
    emit("s32i", "t0,sp,24");
    emit("l32i", "t0,sp,28");
    emit("slli", "t0,t0,1");
    emit("or", "t0,t0,t5");
    emit("s32i", "t0,sp,28");
    emit("j", Lloop);

    emitLabel(Ldone);
    if (!isUnsigned) {
        std::string LskipNegQ = newLabel(), LskipNegR = newLabel();
        emit("l32i", "t3,sp,40");
        emit("l32i", "t0,sp,44");
        emit("xor", "t3,t3,t0");
        emit("beqz", cat("t3,", LskipNegQ));
        emit("l32i", "t0,sp,24");
        emit("l32i", "t1,sp,28");
        genNegate64();
        emit("s32i", "t0,sp,24");
        emit("s32i", "t1,sp,28");
        emitLabel(LskipNegQ);
        emit("l32i", "t3,sp,40");
        emit("beqz", cat("t3,", LskipNegR));
        emit("l32i", "t0,sp,16");
        emit("l32i", "t1,sp,20");
        genNegate64();
        emit("s32i", "t0,sp,16");
        emit("s32i", "t1,sp,20");
        emitLabel(LskipNegR);
    }
}

void Esp8266Codegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("addi", "sp,sp,-8");
    emit("s32i", "t0,sp,0");
    emit("s32i", "t1,sp,4");
    genExpr(rhs);
    emit("mov", "t3,t0");
    emit("l32i", "t0,sp,0");
    emit("l32i", "t1,sp,4");
    emit("addi", "sp,sp,8");
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("beqz", cat("t3,", Ldone));
    emit("addi", "t3,t3,-1");
    if (isLeft) {
        emit("extui", "t4,t0,31,1");
        emit("slli", "t0,t0,1");
        emit("slli", "t1,t1,1");
        emit("or", "t1,t1,t4");
    } else {
        emit("slli", "t4,t1,31");
        emit("srli", "t0,t0,1");
        emit("or", "t0,t0,t4");
        emit((isUnsigned ? "srli" : "srai"), "t1,t1,1");
    }
    emit("j", Lloop);
    emitLabel(Ldone);
}

void Esp8266Codegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs,
                                     bool isUnsigned) {
    genExpr(lhs);
    emit("addi", "sp,sp,-8");
    emit("s32i", "t0,sp,0");
    emit("s32i", "t1,sp,4");
    genExpr(rhs);
    emit("mov", "t5,t0");
    emit("mov", "t6,t1");
    emit("l32i", "t3,sp,0");
    emit("l32i", "t4,sp,4");
    emit("addi", "sp,sp,8");  // t3:t4 = lhs(lo:hi), t5:t6 = rhs(lo:hi)
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "==" || op == "!=") {
        std::string Lmid = newLabel();
        safeBranch("bne", "t3", "t5", (op == "==" ? Lfalse : Ltrue), Lmid);
        emitLabel(Lmid);
        safeBranch("bne", "t4", "t6", (op == "==" ? Lfalse : Ltrue), (op == "==" ? Ltrue : Lfalse));
    } else {
        // Compare high words first (hi signedness per isUnsigned); if equal, fall back to an
        // unsigned low-word compare.
        std::string hiLt = isUnsigned ? "bltu" : "blt";
        std::string Lhi = newLabel();
        std::string Lmid = newLabel();
        safeBranch("beq", "t4", "t6", Lhi, Lmid);
        emitLabel(Lmid);
        if (op == "<" || op == "<=") {
            safeBranch(hiLt, "t4", "t6", Ltrue, Lfalse);
        } else {
            safeBranch(hiLt, "t6", "t4", Ltrue, Lfalse);
        }
        emitLabel(Lhi);
        if (op == "<") {
            safeBranch("bltu", "t3", "t5", Ltrue, Lfalse);
        } else if (op == ">") {
            safeBranch("bltu", "t5", "t3", Ltrue, Lfalse);
        } else if (op == "<=") {
            safeBranch("bltu", "t5", "t3", Lfalse, Ltrue);
        } else {  // ">="
            safeBranch("bltu", "t3", "t5", Lfalse, Ltrue);
        }
    }
    emitLabel(Ltrue);
    emit("movi", "t0,1");
    emit("j", Ldone);
    emitLabel(Lfalse);
    emit("movi", "t0,0");
    emitLabel(Ldone);
}

void Esp8266Codegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") { emit("add", "t0,t0,t1"); return; }
    if (op == "-") { emit("sub", "t0,t0,t1"); return; }
    if (op == "*") { emit("mull", "t0,t0,t1"); return; }
    if (op == "&") { emit("and", "t0,t0,t1"); return; }
    if (op == "|") { emit("or", "t0,t0,t1"); return; }
    if (op == "^") { emit("xor", "t0,t0,t1"); return; }
    if (op == "<<" || op == ">>") {
        std::string Lloop = newLabel(), Ldone = newLabel();
        emitLabel(Lloop);
        emit("beqz", cat("t1,", Ldone));
        emit("addi", "t1,t1,-1");
        emit((op == "<<" ? "slli" : (isUnsigned ? "srli" : "srai")), "t0,t0,1");
        emit("j", Lloop);
        emitLabel(Ldone);
        return;
    }
    // "/" or "%": software divide (no DIV32 option) on the two 32-bit operands already in t0/t1
    // (old, rhs) - delegates to the same bit-serial core genDivMod()/genWideDivMod() use, after
    // zero/sign-extending both into 64-bit pairs (pushed hi-then-lo, matching
    // divModCoreOnStack()'s own precondition). `type` itself only forces unsigned division
    // when it's already int-rank-or-wider - a *narrower* unsigned type promotes to plain
    // signed `int` first.
    isUnsigned = (isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned;
    emit("mov", "t3,t1");
    if (isUnsigned) emit("movi", "t1,0"); else emit("srai", "t1,t0,31");
    emit("addi", "sp,sp,-8");
    emit("s32i", "t1,sp,0");
    emit("s32i", "t0,sp,4");
    emit("mov", "t0,t3");
    if (isUnsigned) emit("movi", "t1,0"); else emit("srai", "t1,t0,31");
    emit("addi", "sp,sp,-8");
    emit("s32i", "t1,sp,0");
    emit("s32i", "t0,sp,4");
    divModCoreOnStack(isUnsigned);
    emit("l32i", "t0,sp," + std::string(op == "%" ? "16" : "24"));
    emit("addi", "sp,sp,52");
}

void Esp8266Codegen::genCompoundThroughT2(const ir::Expr &e) {
    emit("addi", "sp,sp,-4");
    emit("s32i", "t2,sp,0");
    genExpr(*e.rhs);
    emit("mov", "t1,t0");
    emit("l32i", "t2,sp,0");
    emit("addi", "sp,sp,4");
    loadOperand("t2", e.type);
    if (e.yieldOld) {
        emit("addi", "sp,sp,-4");
        emit("s32i", "t0,sp,0");
    }
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
    narrowT0To(e.type);
    if (e.yieldOld) {
        emit("mov", "t1,t0");
        emit("l32i", "t0,sp,0");
        emit("addi", "sp,sp,4");
        emit("mov", "t3,t0");
        emit("mov", "t0,t1");
        storeOperand("t2", e.type);
        emit("mov", "t0,t3");
    } else {
        storeOperand("t2", e.type);
    }
}

void Esp8266Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAdd(*e.lhs, *e.rhs, op == "+");
            return;
        }
        genExpr(*e.lhs);
        emit("addi", "sp,sp,-4");
        emit("s32i", "t0,sp,0");
        genExpr(*e.rhs);
        emit("l32i", "t1,sp,0");
        emit("addi", "sp,sp,4");
        if (op == "+") {
            emit("add", "t0,t1,t0");
        } else {
            emit("sub", "t0,t1,t0");
        }
        return;
    }
    if (op == "*") {
        if (wide) {
            genWideMul(*e.lhs, *e.rhs);
        } else {
            genMul(*e.lhs, *e.rhs);
        }
        return;
    }
    if (op == "/" || op == "%") {
        if (wide) {
            genWideDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/op == "%", isUnsigned);
        } else {
            genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/op == "%", isUnsigned);
        }
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = op == "&" ? "and" : op == "|" ? "or" : "xor";
        if (wide) {
            genExpr(*e.lhs);
            emit("addi", "sp,sp,-8");
            emit("s32i", "t0,sp,0");
            emit("s32i", "t1,sp,4");
            genExpr(*e.rhs);
            emit("mov", "t3,t0");
            emit("mov", "t4,t1");
            emit("l32i", "t0,sp,0");
            emit("l32i", "t1,sp,4");
            emit("addi", "sp,sp,8");
            emit(insn, "t0,t0,t3");
            emit(insn, "t1,t1,t4");
            return;
        }
        genExpr(*e.lhs);
        emit("addi", "sp,sp,-4");
        emit("s32i", "t0,sp,0");
        genExpr(*e.rhs);
        emit("l32i", "t1,sp,0");
        emit("addi", "sp,sp,4");
        emit(insn, "t0,t1,t0");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
            return;
        }
        genExpr(*e.lhs);
        emit("addi", "sp,sp,-4");
        emit("s32i", "t0,sp,0");
        genExpr(*e.rhs);
        emit("mov", "t1,t0");
        emit("l32i", "t0,sp,0");
        emit("addi", "sp,sp,4");
        std::string Lloop = newLabel(), Ldone = newLabel();
        emitLabel(Lloop);
        emit("beqz", cat("t1,", Ldone));
        emit("addi", "t1,t1,-1");
        emit((op == "<<" ? "slli" : (isUnsigned ? "srli" : "srai")), "t0,t0,1");
        emit("j", Lloop);
        emitLabel(Ldone);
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
    genCompare(op, *e.lhs, *e.rhs);
}

void Esp8266Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("addi", "sp,sp,-4");
    emit("s32i", "t0,sp,0");
    genExpr(rhs);
    emit("l32i", "t1,sp,0");
    emit("addi", "sp,sp,4");
    emit("mull", "t0,t1,t0");
}

// Software divide/remainder (no DIV32 option on this core - see docs/platforms.md): delegates
// to the same 64-bit bit-serial routine genWideDivMod() implements, by zero/sign-extending both
// 32-bit operands into pairs first and taking the low word of the result.
// Software divide/remainder (no DIV32 option on this core - see docs/platforms.md): zero/sign-
// extends both 32-bit operands into pairs and delegates to the same bit-serial core
// genWideDivMod() uses, taking only the low word of the result.
void Esp8266Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    if (isUnsigned) emit("movi", "t1,0"); else emit("srai", "t1,t0,31");
    emit("addi", "sp,sp,-8");
    emit("s32i", "t1,sp,0");
    emit("s32i", "t0,sp,4");
    genExpr(rhs);
    if (isUnsigned) emit("movi", "t1,0"); else emit("srai", "t1,t0,31");
    emit("addi", "sp,sp,-8");
    emit("s32i", "t1,sp,0");
    emit("s32i", "t0,sp,4");
    divModCoreOnStack(isUnsigned);
    emit("l32i", "t0,sp," + std::to_string(wantRemainder ? 16 : 24));
    emit("addi", "sp,sp,52");
}

void Esp8266Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    if (isWide(lhs.type)) {
        genWideCompare(op, lhs, rhs, lhs.type.isUnsigned);
        return;
    }
    bool isUnsigned = lhs.type.isUnsigned;
    genExpr(lhs);
    emit("addi", "sp,sp,-4");
    emit("s32i", "t0,sp,0");
    genExpr(rhs);
    emit("l32i", "t1,sp,0");
    emit("addi", "sp,sp,4");  // t1 = lhs, t0 = rhs
    std::string ltMnem = isUnsigned ? "bltu" : "blt";
    std::string geMnem = isUnsigned ? "bgeu" : "bge";
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "<") {
        safeBranch(ltMnem, "t1", "t0", Ltrue, Lfalse);
    } else if (op == ">") {
        safeBranch(ltMnem, "t0", "t1", Ltrue, Lfalse);
    } else if (op == "<=") {
        safeBranch(geMnem, "t0", "t1", Ltrue, Lfalse);
    } else if (op == ">=") {
        safeBranch(geMnem, "t1", "t0", Ltrue, Lfalse);
    } else if (op == "==") {
        safeBranch("beq", "t1", "t0", Ltrue, Lfalse);
    } else if (op == "!=") {
        safeBranch("bne", "t1", "t0", Ltrue, Lfalse);
    } else {
        err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
    }
    emitLabel(Ltrue);
    emit("movi", "t0,1");
    emit("j", Ldone);
    emitLabel(Lfalse);
    emit("movi", "t0,0");
    emitLabel(Ldone);
}

void Esp8266Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("or", "t0,t0,t1");
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    std::string Lmid = newLabel(), Lend = newLabel();
    safeBranchZ("beqz", "t0", Lfalse, Lmid);
    emitLabel(Lmid);
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or", "t0,t0,t1");
    safeBranchZ("beqz", "t0", Lfalse, Lend);
    emitLabel(Lend);
    emit("j", Ltrue);
    emitLabel(Lfalse);
    emit("movi", "t0,0");
    emit("j", Ldone);
    emitLabel(Ltrue);
    emit("movi", "t0,1");
    emitLabel(Ldone);
}

void Esp8266Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("or", "t0,t0,t1");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    std::string Lmid = newLabel(), Lend = newLabel();
    safeBranchZ("bnez", "t0", Ltrue, Lmid);
    emitLabel(Lmid);
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or", "t0,t0,t1");
    safeBranchZ("bnez", "t0", Ltrue, Lend);
    emitLabel(Lend);
    emit("j", Lfalse);
    emitLabel(Ltrue);
    emit("movi", "t0,1");
    emit("j", Ldone);
    emitLabel(Lfalse);
    emit("movi", "t0,0");
    emitLabel(Ldone);
}

void Esp8266Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or", "t0,t0,t1");
    std::string Lz = newLabel(), Lnz = newLabel(), Ld = newLabel();
    safeBranchZ("beqz", "t0", Lz, Lnz);
    emitLabel(Lnz);
    emit("movi", "t0,0");
    emit("j", Ld);
    emitLabel(Lz);
    emit("movi", "t0,1");
    emitLabel(Ld);
}

std::optional<std::string> Esp8266Codegen::assembleInProcess(const std::string &asmText,
                                                               const std::string &format) const {
    if (format == "raw") return assembleEsp8266(asmText);
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleEsp8266Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> Esp8266Codegen::debugMap(const std::string &asmText, const std::string &format,
                                                      const std::string &sourcePath) const {
    (void)format;
    return assembleEsp8266DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> Esp8266Codegen::debugMapPreLink(const std::string &asmText,
                                                            const std::string &sourcePath) const {
    return assembleEsp8266DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

void Esp8266Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
