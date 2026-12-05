#include "ParrotVmCodegen.h"

#include <climits>
#include <cstdint>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Cells above the globals region for the bump-allocated call frames.
constexpr long kStackReserve = 65536;
}  // namespace

int ParrotVmCodegen::funcIndex(const ir::Function *fn) {
    auto it = funcIndices_.find(fn);
    if (it != funcIndices_.end()) return it->second;
    int idx = static_cast<int>(funcTable_.size());
    funcIndices_[fn] = idx;
    funcTable_.push_back(fn);
    return idx;
}

long ParrotVmCodegen::normalizeConst(long v, Type t) const {
    if (isPointer(t) || t.base == BaseType::Struct || t.base == BaseType::Union) return v;
    int w = widthOfType(t);
    if (w >= 8) return v;
    uint64_t mask = (uint64_t{1} << (8 * w)) - 1;
    uint64_t u = static_cast<uint64_t>(v) & mask;
    if (!t.isUnsigned && (u >> (8 * w - 1)) != 0) u |= ~mask;
    return static_cast<long>(u);
}

bool ParrotVmCodegen::isWideUnsigned(Type t) const {
    return !isPointer(t) && t.base != BaseType::Struct && t.base != BaseType::Union && t.isUnsigned && widthOfType(t) >= 8;
}

// IMCC reads an integer literal as a signed 64-bit value, so LLONG_MIN (whose magnitude does
// not fit) is built from LLONG_MIN + 1.
std::string ParrotVmCodegen::loadConst(long v) {
    std::string reg = newReg();
    if (v == LONG_MIN) {
        emit(reg, cat("= ", LONG_MIN + 1));
        emit("sub", cat(reg, ", ", reg, ", 1"));
        return reg;
    }
    emit(reg, cat("= ", v));
    return reg;
}

// Unsigned keeps `x & mask`; signed is `((x & mask) ^ sign) - sign`.
std::string ParrotVmCodegen::narrow(const std::string &reg, Type to) {
    if (isPointer(to) || to.base == BaseType::Struct || to.base == BaseType::Union) return reg;
    int w = widthOfType(to);
    if (w >= 8) return reg;
    long mask = static_cast<long>((uint64_t{1} << (8 * w)) - 1);
    long signBit = 1L << (8 * w - 1);
    std::string masked = newReg();
    emit("band", cat(masked, ", ", reg, ", ", mask));
    if (to.isUnsigned) return masked;
    std::string flipped = newReg();
    emit("bxor", cat(flipped, ", ", masked, ", ", signBit));
    std::string result = newReg();
    emit("sub", cat(result, ", ", flipped, ", ", signBit));
    return result;
}

std::string ParrotVmCodegen::loadMem(const std::string &addrReg, Type t) {
    std::string reg = newReg();
    emit(reg, cat("= mem[", addrReg, "]"));
    return narrow(reg, t);
}

void ParrotVmCodegen::storeMem(const std::string &addrReg, const std::string &valueReg, Type t) {
    std::string narrowed = narrow(valueReg, t);
    emit(cat("mem[", addrReg, "]"), cat("= ", narrowed));
}

std::string ParrotVmCodegen::slotAddress(const ir::Slot *slot) {
    std::string reg = newReg();
    if (slot->kind == ir::SlotKind::Global) {
        emit(reg, cat("= ", globalOffsets_.at(slot)));
        return reg;
    }
    long off = localOffsets_.at(slot);
    if (off == 0) {
        emit(reg, "= rcc_fp");
    } else {
        emit("add", cat(reg, ", rcc_fp, ", off));
    }
    return reg;
}

// An array slot's elements start at the slot itself; indexing a scalar slot (an int holding
// an address) starts at the address the slot holds.
std::string ParrotVmCodegen::elementAddress(const ir::Slot *slot, const ir::Expr &idxExpr) {
    std::string base = slot->arraySize > 0 ? slotAddress(slot) : loadSlot(slot);
    std::string idx = genExpr(idxExpr);
    int elemW = widthOfType(slot->type);
    std::string scaled = idx;
    if (elemW != 1) {
        scaled = newReg();
        emit("mul", cat(scaled, ", ", idx, ", ", elemW));
    }
    std::string addr = newReg();
    emit("add", cat(addr, ", ", base, ", ", scaled));
    return addr;
}

std::string ParrotVmCodegen::loadSlot(const ir::Slot *slot) { return loadMem(slotAddress(slot), slot->type); }

void ParrotVmCodegen::storeSlot(const ir::Slot *slot, const std::string &valueReg) {
    storeMem(slotAddress(slot), valueReg, slot->type);
}

std::string ParrotVmCodegen::genAddress(const ir::Expr &e) {
    if (e.kind == ir::ExprKind::Var) return slotAddress(e.slot);
    if (e.kind == ir::ExprKind::Index) return elementAddress(e.slot, *e.lhs);
    if (e.kind == ir::ExprKind::Func) return loadConst(funcIndex(e.func));
    err(e.line, "internal: unhandled addressable-operand kind in parrotvm backend");
}

// a <u b as a signed comparison of both operands with their sign bits flipped.
std::string ParrotVmCodegen::unsignedLess(const std::string &a, const std::string &b) {
    std::string minReg = loadConst(LONG_MIN);
    std::string fa = newReg(), fb = newReg(), d = newReg();
    emit("bxor", cat(fa, ", ", a, ", ", minReg));
    emit("bxor", cat(fb, ", ", b, ", ", minReg));
    emit("islt", cat(d, ", ", fa, ", ", fb));
    return d;
}

// 64-bit unsigned a / b (or a % b) from signed ops: a divisor with its top bit set gives a
// quotient of 0 or 1; otherwise the quotient of a >>> 1 doubled is at most one short.
std::string ParrotVmCodegen::unsignedDivMod(const std::string &a, const std::string &b, bool wantRemainder) {
    std::string q = newReg(), r = newReg();
    std::string Lbig = newLabel(), Ldone = newLabel();
    std::string big = newReg();
    emit("islt", cat(big, ", ", b, ", 0"));
    emit("if", cat(big, " goto ", Lbig));
    std::string half = newReg(), q0 = newReg(), prod = newReg();
    emit("lsr", cat(half, ", ", a, ", 1"));
    emit("div", cat(q0, ", ", half, ", ", b));
    emit("shl", cat(q, ", ", q0, ", 1"));
    emit("mul", cat(prod, ", ", q, ", ", b));
    emit("sub", cat(r, ", ", a, ", ", prod));
    std::string less = unsignedLess(r, b);
    emit("if", cat(less, " goto ", Ldone));
    emit("add", cat(q, ", ", q, ", 1"));
    emit("sub", cat(r, ", ", r, ", ", b));
    emit("goto", Ldone);
    emitLabel(Lbig);
    std::string below = unsignedLess(a, b);
    emit("iseq", cat(q, ", ", below, ", 0"));
    std::string prod2 = newReg();
    emit("mul", cat(prod2, ", ", q, ", ", b));
    emit("sub", cat(r, ", ", a, ", ", prod2));
    emitLabel(Ldone);
    return wantRemainder ? r : q;
}

std::string ParrotVmCodegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string a = genExpr(lhs), b = genExpr(rhs), d = newReg();
    if (isWideUnsigned(lhs.type) && op != "==" && op != "!=") {
        if (op == "<") return unsignedLess(a, b);
        if (op == ">") return unsignedLess(b, a);
        std::string lt = op == "<=" ? unsignedLess(b, a) : unsignedLess(a, b);
        emit("iseq", cat(d, ", ", lt, ", 0"));
        return d;
    }
    if (op == "==") {
        emit("iseq", cat(d, ", ", a, ", ", b));
    } else if (op == "!=") {
        emit("isne", cat(d, ", ", a, ", ", b));
    } else if (op == "<") {
        emit("islt", cat(d, ", ", a, ", ", b));
    } else if (op == "<=") {
        emit("isle", cat(d, ", ", a, ", ", b));
    } else if (op == ">") {
        emit("islt", cat(d, ", ", b, ", ", a));
    } else if (op == ">=") {
        emit("isle", cat(d, ", ", b, ", ", a));
    } else {
        err(lhs.line, "internal: unhandled comparison operator '" + op + "' in parrotvm backend");
    }
    return d;
}

void ParrotVmCodegen::genCondBranch(const ir::Expr &cond, const std::string &Lfalse) {
    if (cond.kind == ir::ExprKind::Binary && cond.op == "&&") {
        genCondBranch(*cond.lhs, Lfalse);
        genCondBranch(*cond.rhs, Lfalse);
        return;
    }
    std::string reg = genExpr(cond);
    emit("unless", cat(reg, " goto ", Lfalse));
}

std::string ParrotVmCodegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string result = newReg();
    std::string Lfalse = newLabel(), Ldone = newLabel();
    genCondBranch(lhs, Lfalse);
    genCondBranch(rhs, Lfalse);
    emit(result, "= 1");
    emit("goto", Ldone);
    emitLabel(Lfalse);
    emit(result, "= 0");
    emitLabel(Ldone);
    return result;
}

std::string ParrotVmCodegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string result = newReg();
    std::string Ltrue = newLabel(), Ldone = newLabel();
    std::string a = genExpr(lhs);
    emit("if", cat(a, " goto ", Ltrue));
    std::string b = genExpr(rhs);
    emit("if", cat(b, " goto ", Ltrue));
    emit(result, "= 0");
    emit("goto", Ldone);
    emitLabel(Ltrue);
    emit(result, "= 1");
    emitLabel(Ldone);
    return result;
}

// `type` is the operation's (already-converted) operand type. A type narrower than 8 bytes
// holds a nonnegative value when unsigned, so only an 8-byte unsigned type needs the
// unsigned sequences.
std::string ParrotVmCodegen::applyBinOp(const std::string &op, const std::string &a, const std::string &b, Type type,
                                        int line) {
    bool wideUnsigned = isWideUnsigned(type);
    std::string d = newReg();
    if (op == "/" || op == "%") {
        if (wideUnsigned) return unsignedDivMod(a, b, op == "%");
        // `div` truncates like C; `mod` rounds toward negative infinity, so the remainder is
        // a - (a / b) * b.
        emit("div", cat(d, ", ", a, ", ", b));
        if (op == "/") return d;
        std::string prod = newReg(), rem = newReg();
        emit("mul", cat(prod, ", ", d, ", ", b));
        emit("sub", cat(rem, ", ", a, ", ", prod));
        return rem;
    }
    if (op == "+") {
        emit("add", cat(d, ", ", a, ", ", b));
    } else if (op == "-") {
        emit("sub", cat(d, ", ", a, ", ", b));
    } else if (op == "*") {
        emit("mul", cat(d, ", ", a, ", ", b));
    } else if (op == "<<") {
        emit("shl", cat(d, ", ", a, ", ", b));
    } else if (op == ">>") {
        emit(wideUnsigned ? "lsr" : "shr", cat(d, ", ", a, ", ", b));
    } else if (op == "&") {
        emit("band", cat(d, ", ", a, ", ", b));
    } else if (op == "^") {
        emit("bxor", cat(d, ", ", a, ", ", b));
    } else if (op == "|") {
        emit("bor", cat(d, ", ", a, ", ", b));
    } else {
        err(line, "internal: unhandled binary operator '" + op + "' in parrotvm backend");
    }
    return d;
}

std::string ParrotVmCodegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    if (op == "&&") return genLogicalAnd(*e.lhs, *e.rhs);
    if (op == "||") return genLogicalOr(*e.lhs, *e.rhs);
    if (op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=") {
        return genCompare(op, *e.lhs, *e.rhs);
    }
    std::string a = genExpr(*e.lhs);
    std::string b = genExpr(*e.rhs);
    return narrow(applyBinOp(op, a, b, e.type, e.line), e.type);
}

std::string ParrotVmCodegen::applyCompoundOp(const ir::Expr &e, const std::string &oldVal,
                                              const std::string &rhsVal) {
    return narrow(applyBinOp(e.op, oldVal, rhsVal, e.type, e.line), e.type);
}

std::string ParrotVmCodegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit:
            return loadConst(normalizeConst(e.intValue, e.type));
        case ir::ExprKind::Var:
            return loadSlot(e.slot);
        case ir::ExprKind::Index:
            return loadMem(elementAddress(e.slot, *e.lhs), e.slot->type);
        case ir::ExprKind::Assign: {
            if (e.lhs) {
                std::string addr = elementAddress(e.slot, *e.lhs);
                std::string val = genExpr(*e.rhs);
                storeMem(addr, val, e.slot->type);
                return val;
            }
            std::string val = genExpr(*e.rhs);
            storeSlot(e.slot, val);
            return val;
        }
        case ir::ExprKind::DerefAssign: {
            std::string addr = genExpr(*e.lhs);
            std::string val = genExpr(*e.rhs);
            storeMem(addr, val, e.type);
            return val;
        }
        case ir::ExprKind::CompoundAssign: {
            std::string addr, oldVal;
            if (e.lhs) {
                addr = elementAddress(e.slot, *e.lhs);
                oldVal = loadMem(addr, e.slot->type);
            } else {
                oldVal = loadSlot(e.slot);
            }
            std::string rhsVal = genExpr(*e.rhs);
            std::string newVal = applyCompoundOp(e, oldVal, rhsVal);
            if (e.lhs) {
                storeMem(addr, newVal, e.slot->type);
            } else {
                storeSlot(e.slot, newVal);
            }
            return e.yieldOld ? oldVal : newVal;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            std::string addr = genExpr(*e.lhs);
            std::string oldVal = loadMem(addr, e.type);
            std::string rhsVal = genExpr(*e.rhs);
            std::string newVal = applyCompoundOp(e, oldVal, rhsVal);
            storeMem(addr, newVal, e.type);
            return e.yieldOld ? oldVal : newVal;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                std::string v = genExpr(*e.rhs);
                std::string d = newReg();
                emit("neg", cat(d, ", ", v));
                return narrow(d, e.type);
            }
            if (e.op == "!") {
                std::string v = genExpr(*e.rhs);
                std::string d = newReg();
                emit("iseq", cat(d, ", ", v, ", 0"));
                return d;
            }
            if (e.op == "~") {
                // ~x == -x - 1 in two's complement.
                std::string v = genExpr(*e.rhs);
                std::string t = newReg();
                emit("neg", cat(t, ", ", v));
                std::string d = newReg();
                emit("sub", cat(d, ", ", t, ", 1"));
                return narrow(d, e.type);
            }
            if (e.op == "*") {
                std::string addr = genExpr(*e.rhs);
                return loadMem(addr, e.type);
            }
            return genAddress(*e.rhs);  // "&"
        }
        case ir::ExprKind::Binary:
            return genBinary(e);
        case ir::ExprKind::Call: {
            if (!funcIndices_.count(e.func)) {
                err(e.line, "parrotvm backend has no runtime library: '" + e.func->sourceName +
                                "' is declared but never defined");
            }
            std::vector<std::string> argRegs;
            argRegs.reserve(e.args.size());
            for (size_t i = 0; i < e.args.size(); i++) {
                std::string v = genExpr(*e.args[i]);
                if (i < e.func->params.size()) v = narrow(v, e.func->params[i]->type);
                argRegs.push_back(v);
            }
            std::string argList;
            for (size_t i = 0; i < argRegs.size(); i++) argList += (i ? ", " : "") + argRegs[i];
            std::string d = newReg();
            emit(d, cat("= '", label(e.func), "'(", argList, ")"));
            return d;
        }
        case ir::ExprKind::CallPtr: {
            // Same argument shape as Call above (minus the narrow() -
            // there's no declared param list to narrow against until the
            // callee is known, same passthrough an unprototyped call's own
            // arguments already get), with the callee itself (a dynamic
            // funcs[] lookup here, rather than a static label) evaluated
            // last, after every argument.
            std::vector<std::string> argRegs;
            argRegs.reserve(e.args.size());
            for (const auto &a : e.args) argRegs.push_back(genExpr(*a));
            std::string idx = genExpr(*e.lhs);
            std::string sub = newReg("P");
            emit(sub, cat("= funcs[", idx, "]"));
            std::string argList;
            for (size_t i = 0; i < argRegs.size(); i++) argList += (i ? ", " : "") + argRegs[i];
            std::string d = newReg();
            emit(d, cat("= ", sub, "(", argList, ")"));
            return d;
        }
        case ir::ExprKind::Intrinsic: {
            // Parrot has no interrupt mask, so the interrupt intrinsics do nothing.
            return loadConst(0);
        }
        case ir::ExprKind::Convert:
            return narrow(genExpr(*e.lhs), e.type);
        case ir::ExprKind::Ternary: {
            std::string result = newReg();
            std::string Lelse = newLabel(), Ldone = newLabel();
            genCondBranch(*e.lhs, Lelse);
            std::string thenVal = genExpr(*e.rhs);
            emit(result, cat("= ", thenVal));
            emit("goto", Ldone);
            emitLabel(Lelse);
            std::string elseVal = genExpr(*e.elseExpr);
            emit(result, cat("= ", elseVal));
            emitLabel(Ldone);
            return result;
        }
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
    err(e.line, "internal: unhandled expression kind in parrotvm backend");
}

void ParrotVmCodegen::genStmt(const ir::Stmt &s) {
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            std::string Lelse = newLabel(), Ldone = newLabel();
            genCondBranch(*s.cond, s.elseStmt ? Lelse : Ldone);
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("goto", Ldone);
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
            genCondBranch(*s.cond, Lend);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("goto", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break:
            emit("goto", loopLabels_.back().second);
            return;
        case ir::StmtKind::Continue:
            emit("goto", loopLabels_.back().first);
            return;
        case ir::StmtKind::Return: {
            bool hasValue = s.initOrReturnOrExpr != nullptr;
            std::string retReg = hasValue ? genExpr(*s.initOrReturnOrExpr) : std::string();
            emitEpilogueAndReturn(hasValue, retReg);
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                int elemW = widthOfType(s.declSlot->type);
                for (size_t i = 0; i < s.declSlot->arrayInit.size(); i++) {
                    const ir::ArrayInitElem &elem = s.declSlot->arrayInit[i];
                    long offset = static_cast<long>(i) * elemW;
                    std::string addr = slotAddress(s.declSlot);
                    if (offset != 0) {
                        std::string moved = newReg();
                        emit("add", cat(moved, ", ", addr, ", ", offset));
                        addr = moved;
                    }
                    std::string val;
                    if (!elem.isSymbol) {
                        val = loadConst(normalizeConst(elem.value, s.declSlot->type));
                    } else if (elem.slot) {
                        val = slotAddress(elem.slot);
                    } else {
                        val = loadConst(funcIndex(elem.func));
                    }
                    emit(cat("mem[", addr, "]"), cat("= ", val));
                }
                return;
            }
            std::string val = s.initOrReturnOrExpr ? genExpr(*s.initOrReturnOrExpr) : loadConst(0);
            storeSlot(s.declSlot, val);
            return;
        }
        case ir::StmtKind::ExprStmt:
            genExpr(*s.initOrReturnOrExpr);
            return;
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            parrotvm::AsmBlock block = parrotvm::checkAsmBlock(s.asmText, s.line);
            for (const auto &l : block.definedLabels) {
                if (!asmLabels_.insert(l).second) {
                    err(s.line, "asm { ... }: label '" + l + "' is defined more than once in function '" +
                                    currentFn_->sourceName + "'");
                }
            }
            asmLabelRefs_.insert(asmLabelRefs_.end(), block.labelRefs.begin(), block.labelRefs.end());
            emitVerbatim(s.asmText);
            return;
        }
        case ir::StmtKind::Label:
            emitLabel(irLabel(s.labelId));
            return;
        case ir::StmtKind::Goto:
            emit("goto", irLabel(s.labelId));
            return;
    }
}

void ParrotVmCodegen::collectLocalDecls(const ir::Stmt *s) {
    if (!s) return;
    switch (s->kind) {
        case ir::StmtKind::Block:
            for (const auto &c : s->body) collectLocalDecls(c.get());
            return;
        case ir::StmtKind::If:
            collectLocalDecls(s->thenStmt.get());
            collectLocalDecls(s->elseStmt.get());
            return;
        case ir::StmtKind::While:
            collectLocalDecls(s->loopBody.get());
            collectLocalDecls(s->postStmt.get());
            return;
        case ir::StmtKind::LocalDecl:
            localOffsets_[s->declSlot] = currentFrameSize_;
            currentFrameSize_ += slotUnits(s->declSlot);
            return;
        default:
            return;
    }
}

void ParrotVmCodegen::emitEpilogueAndReturn(bool hasValue, const std::string &retReg) {
    std::string value = retReg;
    if (hasValue && currentFn_ && !currentFn_->isVoid) value = narrow(retReg, currentFn_->returnType);
    if (!hasValue || currentFn_->isVoid) value = loadConst(0);
    std::string newSp = newReg();
    emit("add", cat(newSp, ", rcc_fp, ", currentFrameSize_));
    emit("regs[0]", cat("= ", newSp));
    emit(".return", cat("(", value, ")"));
}

void ParrotVmCodegen::genFunction(const ir::FunctionBody &fn) {
    const ir::Function *f = fn.func;
    currentFn_ = f;
    asmLabels_.clear();
    asmLabelRefs_.clear();

    localOffsets_.clear();
    currentFrameSize_ = 0;
    for (ir::Slot *p : f->params) {
        localOffsets_[p] = currentFrameSize_;
        currentFrameSize_ += slotUnits(p);
    }
    collectLocalDecls(fn.body.get());

    emitRaw(cat(".sub '", label(f), "'"));
    for (ir::Slot *p : f->params) {
        emit(".param", cat("int rcc_p", p->paramIndex));
    }
    emit(".local", "pmc mem");
    emit(".local", "pmc regs");
    emit(".local", "pmc funcs");
    emit(".local", "int rcc_fp");
    emit("mem", "= get_global '$mem'");
    emit("regs", "= get_global '$regs'");
    emit("funcs", "= get_global '$funcs'");
    emit("rcc_fp", "= regs[0]");
    if (currentFrameSize_ > 0) emit("sub", cat("rcc_fp, rcc_fp, ", currentFrameSize_));
    emit("regs[0]", "= rcc_fp");
    for (ir::Slot *p : f->params) {
        std::string addr = slotAddress(p);
        storeMem(addr, cat("rcc_p", p->paramIndex), p->type);
    }

    genStmt(*fn.body);
    emitEpilogueAndReturn(false, "");
    emitRaw(".end");

    for (const auto &[name, line] : asmLabelRefs_) {
        if (!asmLabels_.count(name)) {
            err(line, "asm { ... }: label '" + name + "' is not defined in an asm { } block of function '" +
                          f->sourceName + "'");
        }
    }
    currentFn_ = nullptr;
}

std::string ParrotVmCodegen::generate(const ir::Program &prog, bool objectMode) {
    (void)objectMode;  // whole-program only: there is no separate-compilation mode.

    globalOffsets_.clear();
    long globalsSize = 0;
    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global || slot->isExternal) continue;
        globalOffsets_[slot.get()] = 1 + globalsSize;  // address 0 is the null pointer
        globalsSize += slotUnits(slot.get());
    }

    funcIndices_.clear();
    funcTable_.clear();
    for (const auto &fb : prog.functionBodies) funcIndex(fb.func);

    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main" && funcIndices_.count(fn.get())) mainFn = fn.get();
    }

    std::string homeFile = mainFn ? mainFn->sourceFile
                            : !prog.functionBodies.empty() ? prog.functionBodies.front().func->sourceFile
                            : !prog.slots.empty()          ? prog.slots.front()->sourceFile
                                                            : std::string();

    std::vector<std::tuple<std::string, size_t, size_t>> ranges;

    long memSize = 1 + globalsSize + kStackReserve;
    size_t startPos = static_cast<size_t>(code_.tellp());
    emitRaw(".sub '_start' :main");
    emit(".local", "pmc mem");
    emit("mem", "= new ['ResizableIntegerArray']");
    emit("mem", cat("= ", memSize));
    emit("set_global", "'$mem', mem");
    emit(".local", "pmc regs");
    emit("regs", "= new ['ResizableIntegerArray']");
    emit("regs", "= 1");
    emit("regs[0]", cat("= ", memSize));
    emit("set_global", "'$regs', regs");
    emit(".local", "pmc funcs");
    emit("funcs", "= new ['ResizablePMCArray']");
    emit("funcs", cat("= ", funcTable_.size()));
    for (size_t i = 0; i < funcTable_.size(); i++) {
        std::string sub = newReg("P");
        emit(sub, cat("= get_global '", label(funcTable_[i]), "'"));
        emit(cat("funcs[", i, "]"), cat("= ", sub));
    }
    emit("set_global", "'$funcs', funcs");
    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global || slot->isExternal) continue;
        long base = globalOffsets_[slot.get()];
        if (slot->arraySize > 0) {
            int elemW = widthOfType(slot->type);
            for (size_t i = 0; i < slot->arrayInit.size(); i++) {
                const ir::ArrayInitElem &elem = slot->arrayInit[i];
                long addr = base + static_cast<long>(i) * elemW;
                long value;
                if (!elem.isSymbol) {
                    value = normalizeConst(elem.value, slot->type);
                } else if (elem.slot) {
                    value = globalOffsets_.at(elem.slot);
                } else {
                    value = funcIndex(elem.func);
                }
                emit(cat("mem[", addr, "]"), cat("= ", loadConst(value)));
            }
        } else if (slot->hasInit) {
            emit(cat("mem[", base, "]"), cat("= ", loadConst(normalizeConst(slot->initValue, slot->type))));
        }
    }
    // main's return value becomes the process exit status, as for a hosted C program.
    if (mainFn) {
        std::string status = newReg();
        std::string args;
        for (size_t i = 0; i < mainFn->params.size(); i++) args += (i ? ", " : "") + loadConst(0);
        emit(status, cat("= '", label(mainFn), "'(", args, ")"));
        emit("exit", status);
    }
    emitRaw(".end");
    ranges.push_back({homeFile, startPos, static_cast<size_t>(code_.tellp())});

    for (const auto &fb : prog.functionBodies) {
        size_t fStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        ranges.push_back({fb.func->sourceFile, fStart, static_cast<size_t>(code_.tellp())});
    }

    std::string text = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : ranges) perFileAsm_[file] += text.substr(s, e - s);
    return text;
}

}  // namespace rcc
