#include "NS32kCodegen.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include "NS32kAssembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

constexpr uint32_t kBaseAddress = kNs32kBaseAddress;

// Where the entry sequence points `sp` before calling main(): above the loaded program and its
// data, growing down into unused RAM.
constexpr uint32_t kInitialSP = 0x00100000u;

std::string imm(int64_t v) { return "$" + std::to_string(v); }

// The condition-code suffix for a comparison operator after `cmpd lhs, rhs`.
std::string condFor(const std::string &op, bool isUnsigned, int line) {
    if (op == "<") return isUnsigned ? "lo" : "lt";
    if (op == ">") return isUnsigned ? "hi" : "gt";
    if (op == "<=") return isUnsigned ? "ls" : "le";
    if (op == ">=") return isUnsigned ? "hs" : "ge";
    if (op == "==") return "eq";
    if (op == "!=") return "ne";
    err(line, "internal: unhandled comparison operator '" + op + "'");
}
}  // namespace

std::string NS32kCodegen::Mem::text() const {
    if (!sym.empty()) {
        std::string m = "@" + sym;
        if (disp > 0) m += "+" + std::to_string(disp);
        if (disp < 0) m += std::to_string(disp);
        return m;
    }
    return std::to_string(disp) + "(" + base + ")";
}

NS32kCodegen::Mem NS32kCodegen::slotMem(const ir::Slot *slot) const {
    Mem m;
    if (slot->kind == ir::SlotKind::Global) {
        m.sym = label(slot);
    } else if (slot->kind == ir::SlotKind::Param) {
        m.base = "fp";
        m.disp = slot->frameOffset;
    } else {
        m.base = "fp";
        m.disp = -ir::localLowOffset(*slot, typeWidths());
    }
    return m;
}

void NS32kCodegen::loadSlotAddr(const std::string &reg, const ir::Slot *slot) {
    emit("addr", cat(slotMem(slot).text(), ", ", reg));
}

void NS32kCodegen::loadImmediate(const std::string &reg, int32_t v) {
    if (v >= -8 && v <= 7) {
        emit("movqd", cat(v, ", ", reg));
        return;
    }
    emit("movd", cat(imm(v), ", ", reg));
}

// ADJSP subtracts its operand from sp, so popping `bytes` adjusts by -bytes.
void NS32kCodegen::popArgs(int bytes) {
    if (bytes == 0) return;
    const char *insn = bytes <= 128 ? "adjspb" : bytes <= 32768 ? "adjspw" : "adjspd";
    emit(insn, imm(-bytes));
}

// A literal element's decimal text; a symbol element is the referenced Slot's or Function's
// label, which `dw` relocates.
std::string NS32kCodegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(static_cast<int32_t>(static_cast<uint32_t>(e.value)));
    return e.slot ? label(e.slot) : label(e.func);
}

// A Global array's storage is one fixed trailer line; `elemType`'s width picks `db`/`dh`/`dw`, and
// a `long long` element splits into two `dw`s, low word first.
void NS32kCodegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType) {
    if (values.empty()) return;
    int w = widthOfType(elemType);
    const char *directive = w == 1 ? "db" : w == 2 ? "dh" : "dw";
    std::ostringstream line;
    line << lbl << ": " << directive << " ";
    bool first = true;
    for (const auto &e : values) {
        if (!first) line << ", ";
        first = false;
        if (w == 8 && !e.isSymbol) {
            auto v = static_cast<uint64_t>(e.value);
            line << static_cast<uint32_t>(v) << ", " << static_cast<uint32_t>(v >> 32);
            continue;
        }
        line << arrayElemText(e);
        if (w == 8) line << ", 0";
    }
    trailer_.push_back(line.str());
}

// A Local array gets fresh frame storage per call, so its initializer is stored at runtime, one
// element per instruction, element i at the array's lowest address plus w*i.
void NS32kCodegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    Mem base = slotMem(slot);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        Mem at = base.at(w * static_cast<int64_t>(i));
        if (elem.isSymbol) {
            const std::string target = elem.slot ? label(elem.slot) : label(elem.func);
            emit("addr", cat("@", target, ", ", at.text()));
            if (w == 8) emit("movqd", cat("0, ", at.at(4).text()));
            continue;
        }
        auto v = static_cast<uint64_t>(elem.value);
        if (w == 8) {
            emit("movd", cat(imm(static_cast<int32_t>(static_cast<uint32_t>(v))), ", ", at.text()));
            emit("movd", cat(imm(static_cast<int32_t>(static_cast<uint32_t>(v >> 32))), ", ", at.at(4).text()));
        } else if (w == 4) {
            emit("movd", cat(imm(static_cast<int32_t>(static_cast<uint32_t>(v))), ", ", at.text()));
        } else if (w == 2) {
            emit("movw", cat(imm(static_cast<int64_t>(v & 0xFFFFu)), ", ", at.text()));
        } else {
            emit("movb", cat(imm(static_cast<int64_t>(v & 0xFFu)), ", ", at.text()));
        }
    }
}

std::string NS32kCodegen::generate(const ir::Program &prog, bool objectMode) {
    perFileAsm_.clear();
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    std::string full;
    auto flush = [&](const std::string &file) {
        std::string chunk = code_.str();
        code_.str("");
        code_.clear();
        full += chunk;
        perFileAsm_[file] += chunk;
    };

    // In `objectMode` the linker supplies the entry sequence once every object is merged; an
    // object file's base is `org 0`, placed by the linker.
    emitRaw(cat("org ", objectMode ? 0 : kBaseAddress));
    emitRaw("");
    if (!objectMode) {
        if (!mainFn) err(0, "no 'main' function defined");
        emitLabel("_start");
        emit("lprd", cat("sp, ", imm(kInitialSP)));
        emit("jsr", cat("@", label(mainFn)));
        emitLabel("done");
        emit("wait");
        emit("br", "done");
        emitRaw("");
    }
    flush(mainFn ? mainFn->sourceFile : std::string());

    for (const auto &fb : prog.functionBodies) {
        genFunction(fb);
        flush(fb.func->sourceFile);
    }

    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        // An external global is only referenced here, never given storage.
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        const size_t before = trailer_.size();
        const std::string lbl = label(slot.get());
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
            if (w == 8) {
                auto uv = static_cast<uint64_t>(v);
                trailer_.push_back(lbl + ": dw " + std::to_string(static_cast<uint32_t>(uv)) + ", " +
                                    std::to_string(static_cast<uint32_t>(uv >> 32)) + "  ; " + slot->sourceName);
            } else {
                const char *directive = w == 1 ? "db" : w == 2 ? "dh" : "dw";
                trailer_.push_back(lbl + ": " + directive + " " +
                                    std::to_string(static_cast<int32_t>(static_cast<uint32_t>(v))) + "  ; " +
                                    slot->sourceName);
            }
        }
        for (size_t i = before; i < trailer_.size(); i++) perFileAsm_[slot->sourceFile] += trailer_[i] + "\n";
    }

    std::ostringstream out;
    out << full;
    for (const auto &line : trailer_) out << line << "\n";
    return out.str();
}

std::map<std::string, std::string> NS32kCodegen::perFileAsm() const { return perFileAsm_; }

void NS32kCodegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    emit("enter", cat("[], ", fn.func->frameSize));
    genStmt(*fn.body);
    emit("exit", "[]");
    emit("ret", "0");
    emitRaw("");
}

void NS32kCodegen::testR0(const ir::Expr &e) {
    if (isWide(e.type)) emit("ord", "r1, r0");
    emit("cmpqd", "0, r0");
}

void NS32kCodegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            testR0(*s.cond);
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("beq", s.elseStmt ? Lelse : Ldone);
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("br", Ldone);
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
            testR0(*s.cond);
            emit("beq", Lend);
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
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            emit("exit", "[]");
            emit("ret", "0");
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                storeSlotValue(s.declSlot);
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
            // `__asmline` lets NS32kAssembler.cpp report an error inside the block against its C
            // source line (the block's first text line is on s.line).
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

void NS32kCodegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                auto v = static_cast<uint64_t>(e.intValue);
                loadImmediate("r0", static_cast<int32_t>(static_cast<uint32_t>(v)));
                loadImmediate("r1", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
                return;
            }
            loadImmediate("r0", static_cast<int32_t>(static_cast<uint32_t>(e.intValue)));
            return;
        }
        case ir::ExprKind::Var: {
            loadSlotValue(e.slot);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {  // slot[idx] = rhs
                genIndexAddr(e.slot, *e.lhs);
                emit("movd", "r2, tos");
                genExpr(*e.rhs);
                emit("movd", "tos, r2");
                storeMem(Mem{"", "r2", 0}, e.slot->type);
                return;
            }
            genExpr(*e.rhs);
            storeSlotValue(e.slot);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            // Stores at e.type's width: the pointee type of a typed pointer, or a plain int for
            // an untyped int used as an address.
            genExpr(*e.lhs);
            emit("movd", "r0, tos");
            genExpr(*e.rhs);
            emit("movd", "tos, r2");
            storeMem(Mem{"", "r2", 0}, e.type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);
                genCompoundThroughR2(e);
                return;
            }
            genExpr(*e.rhs);
            emit("movd", "r0, r1");
            loadSlotValue(e.slot);  // r0 = old
            if (e.yieldOld) emit("movd", "r0, tos");
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowR0To(e.type);
            storeSlotValue(e.slot);
            if (e.yieldOld) emit("movd", "tos, r0");
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);
            emit("movd", "r0, r2");
            genCompoundThroughR2(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testR0(*e.lhs);
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("beq", Lelse);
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
                    genNegate64("r0", "r1");
                } else {
                    emit("negd", "r0, r0");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);
                emit("movd", "r0, r2");
                loadMem(Mem{"", "r2", 0}, e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("comd", "r0, r0");
                if (isWide(e.rhs->type)) emit("comd", "r1, r1");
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
            // Pushed right to left, so argument 0 ends up nearest the stack top at 8(fp) in the
            // callee; a wide argument pushes its high word first so its low word sits at the
            // lower address, matching a wide Param's frameOffset layout.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    pushWide();
                    totalBytes += 8;
                } else {
                    emit("movd", "r0, tos");
                    totalBytes += 4;
                }
            }
            emit("jsr", cat("@", label(e.func)));
            popArgs(totalBytes);
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same push convention as the Call case above. The callee's own
            // address (e.lhs) is evaluated LAST, after every argument, since
            // genExpr() uses r0 as its own working register and would
            // otherwise clobber it before the call.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    pushWide();
                    totalBytes += 8;
                } else {
                    emit("movd", "r0, tos");
                    totalBytes += 4;
                }
            }
            genExpr(*e.lhs);
            emit("jsr", "0(r0)");
            popArgs(totalBytes);
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Func: {
            err(e.line, "internal: a bare function name has no value outside '&'");
        }
        case ir::ExprKind::Intrinsic: {
            // No interrupt dispatch table is set up on this bare-metal target, so interrupt
            // enable/disable is a no-op.
            (void)e;
            return;
        }
    }
}

// Leaves slot[idx]'s address in r2. `arraySize > 0` means the base is a known address (a
// Global's label, or a Local's lowest address); otherwise `slot` is a pointer variable whose
// value is the base. The index is scaled by the element width.
void NS32kCodegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);
    int shift = elemShift(slot->type);
    if (shift > 0) {
        emit("ashd", cat(imm(shift), ", r0"));
    } else if (shift < 0) {
        emit("muld", cat(imm(widthOfType(slot->type)), ", r0"));
    }
    if (slot->arraySize > 0) {
        loadSlotAddr("r2", slot);
    } else {
        emit("movd", cat(slotMem(slot).text(), ", r2"));
    }
    emit("addd", "r0, r2");
}

void NS32kCodegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadMem(Mem{"", "r2", 0}, e.slot->type);
}

void NS32kCodegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") { emit("addd", "r1, r0"); return; }
    if (op == "-") { emit("subd", "r1, r0"); return; }
    if (op == "*") { emit("muld", "r1, r0"); return; }
    if (op == "&") { emit("andd", "r1, r0"); return; }
    if (op == "|") { emit("ord", "r1, r0"); return; }
    if (op == "^") { emit("xord", "r1, r0"); return; }
    if (op == "<<") { emit("lshd", "r1, r0"); return; }
    if (op == ">>") {
        // A negative count shifts right; ASH fills with the sign bit, LSH with zeros.
        emit("negd", "r1, r3");
        emit(isUnsigned ? "lshd" : "ashd", "r3, r0");
        return;
    }
    // "/" or "%": the dividend is `old` (r0) and the divisor `rhs` (r1).
    // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
    // *narrower* unsigned type promotes to plain signed `int` first, same as a signed one, so
    // the plain `isUnsigned` above (correct for `>>`, which really does want the storage type's
    // own signedness) would wrongly force this unsigned too. See IRBuilder.cpp's own
    // buildCompoundRhs() for the matching half of this fix.
    emit("movd", "r0, r3");
    emit("movd", "r1, r0");
    emit("movd", "r3, r1");
    genDivide32(op == "%", (type.isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned);
}

void NS32kCodegen::genCompoundThroughR2(const ir::Expr &e) {
    emit("movd", "r2, tos");
    genExpr(*e.rhs);
    emit("movd", "r0, r1");
    emit("movd", "tos, r2");
    loadMem(Mem{"", "r2", 0}, e.type);
    if (e.yieldOld) emit("movd", "r0, tos");
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
    narrowR0To(e.type);
    storeMem(Mem{"", "r2", 0}, e.type);
    if (e.yieldOld) emit("movd", "tos, r0");
}

void NS32kCodegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        loadSlotAddr("r0", operand.slot);
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("movd", "r2, r0");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("addr", cat("@", label(operand.func), ", r0"));
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void NS32kCodegen::loadMem(const Mem &mem, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit(type.isUnsigned ? "movzbd" : "movxbd", cat(mem.text(), ", r0"));
    } else if (w == 2) {
        emit(type.isUnsigned ? "movzwd" : "movxwd", cat(mem.text(), ", r0"));
    } else if (w == 4) {
        emit("movd", cat(mem.text(), ", r0"));
    } else {
        emit("movd", cat(mem.text(), ", r0"));
        emit("movd", cat(mem.at(4).text(), ", r1"));
    }
}

void NS32kCodegen::storeMem(const Mem &mem, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("movb", cat("r0, ", mem.text()));
    } else if (w == 2) {
        emit("movw", cat("r0, ", mem.text()));
    } else if (w == 4) {
        emit("movd", cat("r0, ", mem.text()));
    } else {
        emit("movd", cat("r0, ", mem.text()));
        emit("movd", cat("r1, ", mem.at(4).text()));
    }
}

void NS32kCodegen::narrowR0To(Type to) {
    int w = widthOfType(to);
    if (w == 1) {
        emit(to.isUnsigned ? "movzbd" : "movxbd", "r0, r0");
    } else if (w == 2) {
        emit(to.isUnsigned ? "movzwd" : "movxwd", "r0, r0");
    }
}

// Operands narrower than `int` are already promoted by IRBuilder, so a conversion only crosses
// the int/`long long` boundary or re-truncates r0 for a narrower target.
void NS32kCodegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    genExpr(*e.lhs);
    if (fromWide && !toWide) {
        narrowR0To(to);
    } else if (!fromWide && toWide) {
        if (from.isUnsigned) {
            emit("movqd", "0, r1");
        } else {
            emit("movd", "r0, r1");
            emit("ashd", "$-31, r1");
        }
    } else if (!fromWide && !toWide) {
        narrowR0To(to);
    }
}

void NS32kCodegen::pushWide() {
    emit("movd", "r1, tos");
    emit("movd", "r0, tos");
}

void NS32kCodegen::popWide(const std::string &lo, const std::string &hi) {
    emit("movd", cat("tos, ", lo));
    emit("movd", cat("tos, ", hi));
}

// `long long` add/sub: the low words' carry or borrow feeds ADDC/SUBC on the high words.
void NS32kCodegen::genWideAddSub(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd) {
    genExpr(lhs);
    pushWide();
    genExpr(rhs);
    popWide("r2", "r3");
    if (isAdd) {
        emit("addd", "r2, r0");
        emit("addcd", "r3, r1");
        return;
    }
    emit("subd", "r0, r2");
    emit("subcd", "r1, r3");
    emit("movd", "r2, r0");
    emit("movd", "r3, r1");
}

// The low 64 bits of a `long long` product: MEI multiplies the low words unsigned into a
// 64-bit r5:r4, and the two cross products only reach the high word.
void NS32kCodegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    pushWide();
    genExpr(rhs);
    popWide("r2", "r3");
    emit("movd", "r2, r4");
    emit("meid", "r0, r4");
    emit("movd", "r2, r6");
    emit("muld", "r1, r6");
    emit("addd", "r6, r5");
    emit("movd", "r3, r6");
    emit("muld", "r0, r6");
    emit("addd", "r6, r5");
    emit("movd", "r4, r0");
    emit("movd", "r5, r1");
}

void NS32kCodegen::genNegate64(const std::string &lo, const std::string &hi) {
    emit("comd", cat(lo, ", ", lo));
    emit("comd", cat(hi, ", ", hi));
    emit("addqd", cat("1, ", lo));
    emit("addcd", cat("$0, ", hi));
}

// Bit-serial restoring division over the 128-bit pair remainder:dividend, all in registers:
//   r1:r0 dividend, becoming the quotient as its bits shift out and quotient bits shift in
//   r3:r2 divisor,  r5:r4 remainder,  r6 bit counter,  r7 sign flags (signed only)
// Signed division divides magnitudes (r7 bit 0 = dividend negative, bit 1 = divisor negative),
// then negates the quotient when exactly one operand was negative and the remainder when the
// dividend was, per C's truncating division. A carry out of the remainder's top bit means it
// reached 2^64, certainly at least the divisor, so the subtract is forced.
void NS32kCodegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    pushWide();
    genExpr(rhs);
    emit("movd", "r0, r2");
    emit("movd", "r1, r3");
    popWide("r0", "r1");

    if (!isUnsigned) {
        std::string LposN = newLabel(), LposD = newLabel();
        emit("movqd", "0, r7");
        emit("cmpqd", "0, r1");
        emit("ble", LposN);
        emit("addqd", "1, r7");
        genNegate64("r0", "r1");
        emitLabel(LposN);
        emit("cmpqd", "0, r3");
        emit("ble", LposD);
        emit("addqd", "2, r7");
        genNegate64("r2", "r3");
        emitLabel(LposD);
    }

    std::string Lloop = newLabel(), Lyes = newLabel(), Lnext = newLabel();
    emit("movqd", "0, r4");
    emit("movqd", "0, r5");
    emit("movd", "$64, r6");
    emitLabel(Lloop);
    emit("addd", "r0, r0");
    emit("addcd", "r1, r1");
    emit("addcd", "r4, r4");
    emit("addcd", "r5, r5");
    emit("bcs", Lyes);
    emit("cmpd", "r5, r3");
    emit("bhi", Lyes);
    emit("blo", Lnext);
    emit("cmpd", "r4, r2");
    emit("blo", Lnext);
    emitLabel(Lyes);
    emit("subd", "r2, r4");
    emit("subcd", "r3, r5");
    emit("addqd", "1, r0");
    emitLabel(Lnext);
    emit("acbd", cat("-1, r6, ", Lloop));

    if (!isUnsigned) {
        std::string LkeepQ = newLabel(), LkeepR = newLabel();
        emit("cmpqd", "0, r7");
        emit("beq", LkeepQ);
        emit("cmpqd", "3, r7");
        emit("beq", LkeepQ);
        genNegate64("r0", "r1");
        emitLabel(LkeepQ);
        emit("tbitd", "$0, r7");
        emit("bfc", LkeepR);
        genNegate64("r4", "r5");
        emitLabel(LkeepR);
    }
    if (wantRemainder) {
        emit("movd", "r4, r0");
        emit("movd", "r5, r1");
    }
}

// A `long long` shifted by a runtime count (already a plain int), one bit per loop iteration:
// left by adding the pair to itself with carry, right by moving the high word's low bit into
// the low word's top bit.
void NS32kCodegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    pushWide();
    genExpr(rhs);
    emit("movd", "r0, r4");
    popWide("r0", "r1");
    std::string Lloop = newLabel(), Ldone = newLabel();
    emit("cmpqd", "0, r4");
    emit("beq", Ldone);
    emitLabel(Lloop);
    if (isLeft) {
        emit("addd", "r0, r0");
        emit("addcd", "r1, r1");
    } else {
        emit("movd", "r1, r3");
        emit("lshd", "$31, r3");
        emit("lshd", "$-1, r0");
        emit("ord", "r3, r0");
        emit(isUnsigned ? "lshd" : "ashd", "$-1, r1");
    }
    emit("acbd", cat("-1, r4, ", Lloop));
    emitLabel(Ldone);
}

// Compares the high words first (signed or unsigned per `isUnsigned`), falling back to an
// unsigned compare of the low words only when the high words are equal.
void NS32kCodegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    genExpr(lhs);
    pushWide();
    genExpr(rhs);
    popWide("r2", "r3");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "==" || op == "!=") {
        emit("cmpd", "r2, r0");
        emit("bne", op == "==" ? Lfalse : Ltrue);
        emit("cmpd", "r3, r1");
        emit("bne", op == "==" ? Lfalse : Ltrue);
        emit("br", op == "==" ? Ltrue : Lfalse);
    } else {
        std::string LhiDiff = newLabel();
        emit("cmpd", "r3, r1");
        emit("bne", LhiDiff);
        emit("cmpd", "r2, r0");
        emit("b" + condFor(op, true, lhs.line), Ltrue);
        emit("br", Lfalse);
        emitLabel(LhiDiff);
        emit("b" + condFor(op, isUnsigned, lhs.line), Ltrue);
    }
    emitLabel(Lfalse);
    emit("movqd", "0, r0");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("movqd", "1, r0");
    emitLabel(Ldone);
}

void NS32kCodegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    // Every arithmetic/bitwise/comparison operand already shares one type, `e.lhs->type`, except
    // for a shift (only the LHS's type matters) and &&/|| (width-independent).
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAddSub(*e.lhs, *e.rhs, op == "+");
            return;
        }
        genExpr(*e.lhs);
        emit("movd", "r0, tos");
        genExpr(*e.rhs);
        emit("movd", "tos, r1");
        if (op == "+") {
            emit("addd", "r1, r0");
        } else {
            emit("subd", "r0, r1");
            emit("movd", "r1, r0");
        }
        return;
    }
    if (op == "*") {
        if (wide) {
            genWideMul(*e.lhs, *e.rhs);
            return;
        }
        genExpr(*e.lhs);
        emit("movd", "r0, tos");
        genExpr(*e.rhs);
        emit("muld", "tos, r0");
        return;
    }
    if (op == "/" || op == "%") {
        if (wide) {
            genWideDivMod(*e.lhs, *e.rhs, op == "%", isUnsigned);
        } else {
            genDivMod(*e.lhs, *e.rhs, op == "%", isUnsigned);
        }
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = op == "&" ? "andd" : op == "|" ? "ord" : "xord";
        genExpr(*e.lhs);
        if (wide) {
            pushWide();
            genExpr(*e.rhs);
            popWide("r2", "r3");
            emit(insn, "r2, r0");
            emit(insn, "r3, r1");
            return;
        }
        emit("movd", "r0, tos");
        genExpr(*e.rhs);
        emit(insn, "tos, r0");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
            return;
        }
        genExpr(*e.lhs);
        emit("movd", "r0, tos");
        genExpr(*e.rhs);
        emit("movd", "r0, r1");
        emit("movd", "tos, r0");
        genCompoundOp(op, operandType, false);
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

void NS32kCodegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("movd", "r0, tos");
    genExpr(rhs);
    emit("movd", "tos, r1");
    genDivide32(wantRemainder, isUnsigned);
}

// QUO/REM divide signed and truncate toward zero, as C does. Unsigned division is DEI on the
// zero-extended dividend in r5:r4, which leaves the remainder in r4 and the quotient in r5.
void NS32kCodegen::genDivide32(bool wantRemainder, bool isUnsigned) {
    if (isUnsigned) {
        emit("movd", "r1, r4");
        emit("movqd", "0, r5");
        emit("deid", "r0, r4");
        emit("movd", wantRemainder ? "r4, r0" : "r5, r0");
        return;
    }
    emit(wantRemainder ? "remd" : "quod", "r0, r1");
    emit("movd", "r1, r0");
}

// Scond stores 1 or 0 straight from the flags `cmpd lhs, rhs` sets.
void NS32kCodegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    if (isWide(lhs.type)) {
        genWideCompare(op, lhs, rhs, lhs.type.isUnsigned);
        return;
    }
    genExpr(lhs);
    emit("movd", "r0, tos");
    genExpr(rhs);
    emit("movd", "tos, r1");
    emit("cmpd", "r1, r0");
    emit("s" + condFor(op, lhs.type.isUnsigned, lhs.line) + "d", "r0");
}

void NS32kCodegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testR0(lhs);
    emit("beq", Lfalse);
    genExpr(rhs);
    testR0(rhs);
    emit("beq", Lfalse);
    emit("movqd", "1, r0");
    emit("br", Ldone);
    emitLabel(Lfalse);
    emit("movqd", "0, r0");
    emitLabel(Ldone);
}

void NS32kCodegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testR0(lhs);
    emit("bne", Ltrue);
    genExpr(rhs);
    testR0(rhs);
    emit("bne", Ltrue);
    emit("movqd", "0, r0");
    emit("br", Ldone);
    emitLabel(Ltrue);
    emit("movqd", "1, r0");
    emitLabel(Ldone);
}

void NS32kCodegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testR0(rhs);
    emit("seqd", "r0");
}

std::optional<std::string> NS32kCodegen::assembleInProcess(const std::string &asmText, const std::string &format) const {
    if (format == "raw") return assembleNs32k(asmText);
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleNs32kObject(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> NS32kCodegen::debugMap(const std::string &asmText, const std::string &format,
                                                  const std::string &sourcePath) const {
    (void)format;
    return assembleNs32kDebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> NS32kCodegen::debugMapPreLink(const std::string &asmText,
                                                         const std::string &sourcePath) const {
    return assembleNs32kDebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

void NS32kCodegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
