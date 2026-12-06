#include "M16cCodegen.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include "M16cAssembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Load/execution start address for a whole-program raw binary; chosen clear
// of the M16C's fixed low-memory special-function-register block
// (0x0000-0x03FF on real silicon).
constexpr uint32_t kBaseAddress = 0x0400;
// Initial stack pointer, comfortably above the loaded program and its data.
constexpr uint32_t kInitialSp = 0xE000;

// The condition that is true exactly when `cond` is false.
std::string inverseJump(const std::string &j) {
    static const std::map<std::string, std::string> inv = {
        {"jeq", "jne"}, {"jne", "jeq"}, {"jlt", "jge"}, {"jge", "jlt"},   {"jle", "jgt"},
        {"jgt", "jle"}, {"jltu", "jgeu"}, {"jgeu", "jltu"}, {"jleu", "jgtu"}, {"jgtu", "jleu"}};
    return inv.at(j);
}
}  // namespace

// A real Jcnd only reaches -127..+128 bytes, so a branch to an arbitrary label hops over a
// `jmp` (which the assembler sizes to reach anywhere) on the inverse condition.
void M16cCodegen::emitJcc(const std::string &jcc, const std::string &target) {
    std::string skip = newLabel();
    emit(inverseJump(jcc), skip);
    emit("jmp", target);
    emitLabel(skip);
}

void M16cCodegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType) {
    if (values.empty()) return;
    const char *directive = widthOfType(elemType) == 1 ? "db" : "dw";
    std::ostringstream line;
    line << lbl << ": " << directive << " ";
    for (size_t i = 0; i < values.size(); i++) {
        if (i > 0) line << ", ";
        line << arrayElemText(values[i]);
    }
    trailer_.push_back(line.str());
}

// A literal element's decimal text, or a symbol element's label text.
std::string M16cCodegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(static_cast<int>(static_cast<uint16_t>(e.value)));
    return e.slot ? label(e.slot) : label(e.func);
}

// Stores arrayInit into `slot`'s frame slots; re-run on every call since a
// Local's storage (unlike a Global's static trailer) isn't pre-set. An
// element's address is `i` strides above element 0's, the array's lowest.
void M16cCodegen::genLocalArrayInit(const ir::Slot *slot) {
    int stride = widthOfType(slot->type) == 1 ? 1 : 2;
    bool isChar = stride == 1;
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &e = slot->arrayInit[i];
        // A symbol element's bare label text is its address: a `mov.w` would instead read the
        // word currently stored at that address, so it needs `mova`, the same instruction
        // genAddrOf()/declareArray()'s own global-initializer path use for the same label text.
        emit(e.isSymbol ? "mova" : "mov.w", cat(arrayElemText(e), ",r0"));
        int off = ir::localLowOffset(*slot, typeWidths()) - stride * static_cast<int>(i);
        std::string mem = fbMem(-off);
        emit((isChar ? "mov.b" : "mov.w"), cat((isChar ? "r0l," : "r0,"), mem));
    }
}

std::string M16cCodegen::generate(const ir::Program &prog, bool objectMode) {
    perFileAsm_.clear();
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    std::string full;
    // Hands the text generated so far to the whole-program output and to the
    // input file it belongs to, leaving code_ empty for the next piece.
    auto flush = [&](const std::string &file) {
        std::string chunk = code_.str();
        code_.str("");
        code_.clear();
        full += chunk;
        perFileAsm_[file] += chunk;
    };

    { emitRaw(cat("org ", (objectMode ? 0 : kBaseAddress))); emitRaw(""); }
    if (!objectMode) {
        emitLabel("_start");
        emit("ldc", cat(kInitialSp, ",sp"));
        emit("jsr.a", label(mainFn));
        { emitLabel("halt"); emit("jmp", "halt"); emitRaw(""); }
    }
    flush(mainFn ? mainFn->sourceFile : std::string());

    for (const auto &fb : prog.functionBodies) {
        genFunction(fb);
        flush(fb.func->sourceFile);
    }

    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        const size_t before = trailer_.size();
        const std::string lbl = label(slot.get());
        if (isAggregateValue(slot->type)) {
            // No struct/union initializer exists in this subset, so this
            // (whether a single aggregate or an array of them - checked
            // ahead of the plain-array branch below, since arraySize > 0
            // means an element count here, not a scalar array of
            // slot->type) is always zero-filled, one byte per element (a
            // struct's size isn't necessarily even).
            int count = std::max(slot->arraySize, 1) * slot->type.structSize;
            declareArray(lbl, std::vector<ir::ArrayInitElem>(count), Type{BaseType::Char, false});
        } else if (slot->arraySize > 0) {
            declareArray(lbl, slot->arrayInit, slot->type);
        } else {
            long v = slot->hasInit ? slot->initValue : 0;
            int w = widthOfType(slot->type);
            if (w <= 2) {
                const char *directive = w == 1 ? "db" : "dw";
                int value = w == 1 ? static_cast<int>(static_cast<uint8_t>(v)) : static_cast<int>(static_cast<uint16_t>(v));
                trailer_.push_back(lbl + ": " + directive + " " + std::to_string(value) + "  ; " + slot->sourceName);
            } else {
                // A `long`/`long long` global's words, least significant first
                // (matching wideWordOperand()).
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
        for (size_t i = before; i < trailer_.size(); i++) perFileAsm_[slot->sourceFile] += trailer_[i] + "\n";
    }

    std::ostringstream out;
    out << full;
    for (const auto &line : trailer_) out << line << "\n";
    return out.str();
}

std::map<std::string, std::string> M16cCodegen::perFileAsm() const { return perFileAsm_; }

void M16cCodegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    // ENTER pushes FB, points FB at it and reserves up to 255 bytes of locals.
    int frame = fn.func->frameSize;
    emit("enter", frame <= 255 ? frame : 0);
    if (frame > 255) emit("add.w", cat(-frame, ",sp"));
    genStmt(*fn.body);
    { emit("exitd"); emitRaw(""); }
}

void M16cCodegen::genStmt(const ir::Stmt &s) {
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
            emitJcc("jeq", (s.elseStmt ? Lelse : Ldone));
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("jmp", Ldone);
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
            emitJcc("jeq", Lend);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("jmp", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("jmp", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("jmp", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                // A wide value sits on the stack (LSW on top); pop it into
                // r0(LSW)..r(words-1)(MSW) before EXITD discards this call's
                // whole frame.
                if (isWide(s.initOrReturnOrExpr->type)) {
                    int words = wordCountOf(s.initOrReturnOrExpr->type);
                    for (int i = 0; i < words; i++) emit("pop.w", cat("r", i));
                }
            }
            emit("exitd");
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
                    storeOperand(operandOf(s.declSlot), s.declSlot->type);
                }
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
            // `__asmline` lets M16cAssembler.cpp report an error inside the block against its C
            // source line (the block's first text line is on s.line).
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
            emit("jmp", irLabel(s.labelId));
            return;
        }
    }
}

void M16cCodegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                genWideLoadLiteral(e.intValue, wordCountOf(e.type));
                return;
            }
            emit("mov.w", cat(static_cast<int>(static_cast<uint16_t>(e.intValue)), ",r0"));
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
            if (e.lhs) {  // slot[idx] = rhs
                genIndexAddr(e.slot, *e.lhs);  // a0 = target address
                emit("push.w", "a0");
                genExpr(*e.rhs);
                if (isWideScalar(e.slot->type)) {
                    int words = wordCountOf(e.slot->type);
                    emit("mov.w", cat("[sp+", (2 * words), "],a0"));
                    for (int i = 0; i < words; i++) {
                        emit("pop.w", "r0");
                        emit("mov.w", "r0,[a0]");
                        if (i + 1 < words) emit("add.w", "2,a0");
                    }
                    emit("add.w", "2,sp");  // discard the saved address
                    return;
                }
                emit("pop.w", "a0");
                if (widthOfType(e.slot->type) == 1) {
                    emit("mov.b", "r0l,[a0]");
                } else {
                    emit("mov.w", "r0,[a0]");
                }
                return;
            }
            if (isWide(e.slot->type)) {
                genExpr(*e.rhs);  // pushes `words` words
                int words = wordCountOf(e.slot->type);
                for (int i = 0; i < words; i++) {
                    emit("mov.w", cat("[sp+", (2 * i), "],r0"));
                    emit("mov.w", cat("r0,", wideWordOperand(e.slot, i)));
                }
                emit("add.w", cat((2 * words), ",sp"));
                return;
            }
            genExpr(*e.rhs);
            storeOperand(operandOf(e.slot), e.slot->type);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            // Stores through at e.type's width; a wide pointee's words are
            // stored through a0 one at a time, advancing it 2 bytes between
            // words.
            genExpr(*e.lhs);  // r0 = pointer value
            emit("mov.w", "r0,a0");
            emit("push.w", "a0");  // save the address below rhs's own pushed words
            genExpr(*e.rhs);
            if (isWide(e.type)) {
                int words = wordCountOf(e.type);
                emit("mov.w", cat("[sp+", (2 * words), "],a0"));
                for (int i = 0; i < words; i++) {
                    emit("pop.w", "r0");
                    emit("mov.w", "r0,[a0]");
                    if (i + 1 < words) emit("add.w", "2,a0");
                }
                emit("add.w", "2,sp");  // discard the now-read saved address word
                return;
            }
            emit("pop.w", "a0");
            if (widthOfType(e.type) == 1) {
                emit("mov.b", "r0l,[a0]");
            } else {
                emit("mov.w", "r0,[a0]");
            }
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (never wide: the front end rejects a wide compound assignment)
                genIndexAddr(e.slot, *e.lhs);  // a0 = target address
                genCompoundThroughA0(e);
                return;
            }
            genExpr(*e.rhs);         // r0 = rhs
            emit("mov.w", "r0,r1");  // r1 = rhs
            loadOperand(operandOf(e.slot), e.type);  // r0 = old
            if (e.yieldOld) emit("push.w", "r0");
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowR0To(e.type);
            storeOperand(operandOf(e.slot), e.type);
            if (e.yieldOld) emit("pop.w", "r0");
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);  // r0 = pointer value
            emit("mov.w", "r0,a0");
            genCompoundThroughA0(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testTruthy(*e.lhs);
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emitJcc("jeq", Lelse);
            genExpr(*e.rhs);
            emit("jmp", Ldone);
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
                    emit("neg.w", "r0");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);  // r0 = pointer value
                emit("mov.w", "r0,a0");
                if (isWide(e.type)) {
                    // Pushes MSW first .. LSW last (ending on top).
                    int words = wordCountOf(e.type);
                    if (words > 1) emit("add.w", cat((2 * (words - 1)), ",a0"));
                    for (int i = words - 1; i >= 0; i--) {
                        emit("mov.w", "[a0],r0");
                        emit("push.w", "r0");
                        if (i > 0) emit("sub.w", "2,a0");
                    }
                    return;
                }
                if (widthOfType(e.type) == 1) {
                    emit("mov.b", "[a0],r0l");
                    extendR0l(e.type);
                } else {
                    emit("mov.w", "[a0],r0");
                }
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                if (isWide(e.rhs->type)) {
                    emit("stc", "sp,a1");
                    for (int i = 0; i < wordCountOf(e.rhs->type); i++) emit("not.w", cat("[a1+", (2 * i), "]"));
                } else {
                    emit("not.w", "r0");
                }
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            // Arguments are pushed last-declared first, so argument 0 ends
            // up closest to the 3-byte return address JSR pushes (matching
            // frameOperand()'s `fb+5` for paramIndex 0). A wide argument
            // pushes its own `words` words directly; a narrow one is pushed
            // here from r0. The caller cleans the pushed words back off.
            int totalWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    totalWords += wordCountOf(e.args[i]->type);
                } else {
                    emit("push.w", "r0");
                    totalWords += 1;
                }
            }
            emit("jsr.a", label(e.func));
            if (totalWords > 0) emit("add.w", cat((2 * totalWords), ",sp"));
            if (isWide(e.type)) {
                // The callee left its wide return value in r0(LSW)..
                // r(words-1)(MSW) (see genStmt()'s Return case); push it
                // back as this expression's result, LSW on top.
                int words = wordCountOf(e.type);
                for (int i = words - 1; i >= 0; i--) emit("push.w", cat("r", i));
            }
            return;
        }
        case ir::ExprKind::CallPtr: {
            // JSRI.A jumps to the 20-bit address in A1A0; a function pointer
            // is a 16-bit address, so A1 (the high half) is zero.
            //
            // Same stack-pushed arguments as the Call case above, pushed
            // first - the callee's own entry address is evaluated LAST,
            // after every argument, since genExpr() uses r0 as scratch and
            // would otherwise clobber it before jsri.a runs.
            int totalWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    totalWords += wordCountOf(e.args[i]->type);
                } else {
                    emit("push.w", "r0");
                    totalWords += 1;
                }
            }
            genExpr(*e.lhs);  // r0 = the callee's own entry address
            emit("mov.w", "r0,a0");
            emit("mov.w", "0,a1");
            emit("jsri.a", "a1a0");
            if (totalWords > 0) emit("add.w", cat((2 * totalWords), ",sp"));
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            emit((e.op == "ion" ? "fset i" : "fclr i"));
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

// Leaves slot[idxExpr]'s effective address in `A0`. `slot->arraySize > 0`
// means a compile-time-known base (taken with MOVA); otherwise `slot` is a
// plain pointer variable, so the base comes from reading its stored value.
//
// Both a Global and a Local array's elements sit at increasing addresses as
// the index increases (frameOperand() gives a Local array's element 0, its
// lowest address), so indexing is always base-plus-scaled-index.
void M16cCodegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);  // r0 = index
    int width = widthOfType(slot->type);
    if (width > 1 && (width & (width - 1)) == 0) {
        emit("shl.w", cat(elemShift(slot->type), ",r0"));
    } else if (width > 1) {
        emit("mul.w", cat(width, ",r0"));  // low word of r2r0 = index * width
    }
    if (slot->arraySize > 0) {
        emit("mova", cat(operandOf(slot), ",a0"));
    } else {
        emit("mov.w", cat(operandOf(slot), ",a0"));
    }
    emit("add.w", "r0,a0");
}

// A `char` element is one byte; a `long`/`long long` one is pushed word by
// word, most significant first, like any other wide value.
void M16cCodegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    if (isWideScalar(e.slot->type)) {
        int words = wordCountOf(e.slot->type);
        emit("add.w", cat((2 * (words - 1)), ",a0"));
        for (int i = words - 1; i >= 0; i--) {
            emit("mov.w", "[a0],r0");
            emit("push.w", "r0");
            if (i > 0) emit("sub.w", "2,a0");
        }
        return;
    }
    if (widthOfType(e.slot->type) == 1) {
        emit("mov.b", "[a0],r0l");
        extendR0l(e.slot->type);
    } else {
        emit("mov.w", "[a0],r0");
    }
}

void M16cCodegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        emit("mova", cat(operandOf(operand.slot), ",r0"));
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("mov.w", "a0,r0");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("mova", cat(label(operand.func), ",r0"));
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void M16cCodegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    // Every operand here shares one common type via `e.lhs->type`, except
    // shift (only the LHS's type matters) and &&/|| (width-independent).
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
        emit("push.w", "r0");
        genExpr(*e.rhs);
        emit("pop.w", "r1");  // r1 = lhs, r0 = rhs
        if (op == "+") {
            emit("add.w", "r1,r0");  // r0 = r0 + r1 = rhs + lhs
        } else {
            emit("sub.w", "r0,r1");  // r1 = r1 - r0 = lhs - rhs
            emit("mov.w", "r1,r0");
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
        emit("push.w", "r0");
        genExpr(*e.rhs);
        emit("pop.w", "r1");  // r1 = lhs, r0 = rhs
        const char *insn = (op == "&") ? "and.w" : (op == "|") ? "or.w" : "xor.w";
        emit(insn, "r1,r0");  // r0 = r0 OP r1 (commutative)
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

// SHL/SHA by R1H: the count is signed (positive = left, negative = right), so
// `>>` negates it; SHA keeps the sign bit for a signed right shift.
void M16cCodegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("push.w", "r0");
    genExpr(rhs);
    emit("mov.b", "r0l,r1h");  // r1h = shift count
    emit("pop.w", "r0");       // r0 = value to shift
    if (!isLeft) emit("neg.b", "r1h");
    emit(((isLeft || isUnsigned) ? "shl.w" : "sha.w"), "r1h,r0");
}

// MUL.W's low result word is identical whether the operands are signed or
// unsigned, so this one routine serves both.
void M16cCodegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("push.w", "r0");
    genExpr(rhs);
    emit("pop.w", "r1");     // r1 = lhs, r0 = rhs
    emit("mul.w", "r1,r0");  // r2:r0 = r0 * r1 (high word:low word)
}

// DIVU.W/DIV.W divide R2R0 by a 16-bit divisor into quotient R0 and
// remainder R2. DIV.W truncates toward zero and gives the remainder the
// dividend's sign, matching C; EXTS.W sign-extends the dividend into R2R0.
void M16cCodegen::genDivModCore(bool wantRemainder, bool isUnsigned) {
    if (isUnsigned) {
        emit("mov.w", "0,r2");
        emit("divu.w", "r1");
    } else {
        emit("exts.w", "r0");
        emit("div.w", "r1");
    }
    if (wantRemainder) emit("mov.w", "r2,r0");
}

void M16cCodegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("push.w", "r0");
    genExpr(rhs);
    emit("mov.w", "r0,r1");  // r1 = divisor
    emit("pop.w", "r0");     // r0 = dividend
    genDivModCore(wantRemainder, isUnsigned);
}

void M16cCodegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    if (op == "==") return emitCompare(lhs, rhs, "jeq");
    if (op == "!=") return emitCompare(lhs, rhs, "jne");
    if (op == "<") return emitCompare(lhs, rhs, isUnsigned ? "jltu" : "jlt");
    if (op == "<=") return emitCompare(lhs, rhs, isUnsigned ? "jleu" : "jle");
    if (op == ">") return emitCompare(lhs, rhs, isUnsigned ? "jgtu" : "jgt");
    if (op == ">=") return emitCompare(lhs, rhs, isUnsigned ? "jgeu" : "jge");
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// `CMP.W src,dst` sets flags for `dst - src`, so `cmp.w r0,r1` (r0=rhs,
// r1=lhs) computes `lhs - rhs`. The true label is only four bytes past the
// Jcnd, well within its reach.
void M16cCodegen::emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &jumpIfTrue) {
    genExpr(lhs);
    emit("push.w", "r0");
    genExpr(rhs);
    emit("pop.w", "r1");     // r1 = lhs, r0 = rhs
    emit("cmp.w", "r0,r1");  // flags = r1 - r0 = lhs - rhs
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit(jumpIfTrue, Ltrue);
    { emit("mov.w", "0,r0"); emit("jmp", Ldone); }
    { emitLabel(Ltrue); emit("mov.w", "1,r0"); }
    emitLabel(Ldone);
}

void M16cCodegen::testTruthy(const ir::Expr &e) {
    if (!isWide(e.type)) {
        emit("cmp.w", "0,r0");
        return;
    }
    int words = wordCountOf(e.type);
    emit("stc", "sp,a1");
    emit("mov.w", "[a1],r0");
    for (int i = 1; i < words; i++) emit("or.w", cat("[a1+", (2 * i), "],r0"));
    emit("add.w", cat((2 * words), ",sp"));
    emit("cmp.w", "0,r0");
}

void M16cCodegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    emitJcc("jeq", Lfalse);
    genExpr(rhs);
    testTruthy(rhs);
    emitJcc("jeq", Lfalse);
    { emitLabel(Ltrue); emit("mov.w", "1,r0"); emit("jmp", Ldone); }
    { emitLabel(Lfalse); emit("mov.w", "0,r0"); }
    emitLabel(Ldone);
}

void M16cCodegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    emitJcc("jne", Ltrue);
    genExpr(rhs);
    testTruthy(rhs);
    emitJcc("jne", Ltrue);
    { emitLabel(Lfalse); emit("mov.w", "0,r0"); emit("jmp", Ldone); }
    { emitLabel(Ltrue); emit("mov.w", "1,r0"); }
    emitLabel(Ldone);
}

void M16cCodegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testTruthy(rhs);
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit("jeq", Ltrue);
    { emit("mov.w", "0,r0"); emit("jmp", Ldone); }
    { emitLabel(Ltrue); emit("mov.w", "1,r0"); }
    emitLabel(Ldone);
}

// Widens the byte just loaded into r0l to all of r0: EXTS.B sign-extends a
// signed `char`, clearing r0h zero-extends an unsigned one.
void M16cCodegen::extendR0l(Type type) {
    if (type.isUnsigned) {
        emit("mov.b", "0,r0h");
    } else {
        emit("exts.b", "r0l");
    }
}

void M16cCodegen::loadOperand(const std::string &mem, Type type) {
    if (widthOfType(type) == 1) {
        emit("mov.b", cat(mem, ",r0l"));
        extendR0l(type);
    } else {
        emit("mov.w", cat(mem, ",r0"));
    }
}

void M16cCodegen::storeOperand(const std::string &mem, Type type) {
    if (widthOfType(type) == 1) {
        emit("mov.b", cat("r0l,", mem));
    } else {
        emit("mov.w", cat("r0,", mem));
    }
}

void M16cCodegen::narrowR0To(Type to) {
    if (widthOfType(to) != 1) return;  // a native word: r0 already holds the full value
    extendR0l(to);
}

void M16cCodegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") {
        emit("add.w", "r1,r0");
        return;
    }
    if (op == "-") {
        emit("sub.w", "r1,r0");
        return;
    }
    if (op == "*") {
        emit("mul.w", "r1,r0");  // r2:r0 = r0*r1 = old*rhs (high word:low word)
        return;
    }
    if (op == "/" || op == "%") {
        // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
        // *narrower* unsigned type promotes to plain signed `int` first, same as a signed one,
        // so the plain `isUnsigned` above would wrongly force this one unsigned too -
        // `rhsUnsigned` accounts for the other operand the same way.
        genDivModCore(op == "%", (isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned);
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = (op == "&") ? "and.w" : (op == "|") ? "or.w" : "xor.w";
        emit(insn, "r1,r0");
        return;
    }
    // "<<" or ">>" - same signed-count convention as genShift().
    emit("mov.b", "r1l,r1h");
    if (op != "<<") emit("neg.b", "r1h");
    emit(((op == "<<" || isUnsigned) ? "shl.w" : "sha.w"), "r1h,r0");
}

// `e.rhs`'s evaluation can recursively reach codegen that clobbers r0-r3, so
// `a0` is stashed on the stack across it; genCompoundOp() itself never
// touches `a0`.
void M16cCodegen::genCompoundThroughA0(const ir::Expr &e) {
    emit("push.w", "a0");    // stash address across rhs's own evaluation
    genExpr(*e.rhs);         // r0 = rhs
    emit("mov.w", "r0,r1");  // r1 = rhs
    emit("pop.w", "a0");     // a0 restored
    bool isByte = widthOfType(e.type) == 1;
    if (isByte) {
        emit("mov.b", "[a0],r0l");  // r0 = old
        extendR0l(e.type);
    } else {
        emit("mov.w", "[a0],r0");
    }
    if (e.yieldOld) emit("push.w", "r0");  // stash old - this expr's own result
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));  // r0 = new (raw), using r0=old, r1=rhs
    narrowR0To(e.type);
    emit((isByte ? "mov.b" : "mov.w"), (isByte ? "r0l,[a0]" : "r0,[a0]"));
    if (e.yieldOld) emit("pop.w", "r0");  // r0 = old (final result)
}

// `[fb+offset]` when the displacement fits dsp:8[FB] (-128..127); otherwise
// points a1 at FB+offset first and addresses through it.
std::string M16cCodegen::fbMem(int offset) {
    if (offset >= -128 && offset <= 127) return offset < 0 ? cat("[fb", offset, "]") : cat("[fb+", offset, "]");
    emit("stc", "fb,a1");
    emit("add.w", cat(offset, ",a1"));
    return "[a1+0]";
}

std::string M16cCodegen::wideWordOperand(const ir::Slot *slot, int wordIndex) {
    int off = 2 * wordIndex;
    if (slot->kind == ir::SlotKind::Global) {
        return off == 0 ? label(slot) : (label(slot) + "+" + std::to_string(off));
    }
    if (slot->kind == ir::SlotKind::Param) return fbMem(slot->frameOffset + kParamBias + off);
    return fbMem(-ir::localLowOffset(*slot, typeWidths()) + off);
}

void M16cCodegen::genWideLoad(const ir::Slot *slot, int words) {
    for (int i = words - 1; i >= 0; i--) {
        emit("mov.w", cat(wideWordOperand(slot, i), ",r0"));
        emit("push.w", "r0");
    }
}

void M16cCodegen::genWideLoadLiteral(long value, int words) {
    auto uv = static_cast<unsigned long>(value);
    for (int i = words - 1; i >= 0; i--) {
        int shiftedWord = static_cast<int>((uv >> (16 * i)) & 0xFFFF);
        emit("push.w", shiftedWord);
    }
}

void M16cCodegen::genWideStore(const ir::Slot *slot, int words) {
    for (int i = 0; i < words; i++) {
        emit("pop.w", "r0");
        emit("mov.w", cat("r0,", wideWordOperand(slot, i)));
    }
}

// Word 0 is a plain `add.w`/`sub.w` (sets the carry/borrow flag), each later
// word folds that flag in via `adc.w`/`sbb.w`. Writing every result word
// over lhs's slot, then discarding rhs's now-stale block, leaves lhs's
// block - holding the result - as the new stack top. Only MOV can address
// [sp+n], so a1 holds a copy of SP for the memory-to-memory operations.
void M16cCodegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words) {
    genExpr(lhs);
    genExpr(rhs);
    emit("stc", "sp,a1");
    for (int i = 0; i < words; i++) {
        std::string rhsOperand = "[a1+" + std::to_string(2 * i) + "]";
        std::string lhsOperand = "[a1+" + std::to_string(2 * words + 2 * i) + "]";
        const char *mnemonic = i == 0 ? (isAdd ? "add.w" : "sub.w") : (isAdd ? "adc.w" : "sbb.w");
        emit(mnemonic, cat(rhsOperand, ",", lhsOperand));
    }
    emit("add.w", cat((2 * words), ",sp"));
}

void M16cCodegen::genWideNegate(int words) {
    emit("stc", "sp,a1");
    for (int i = 0; i < words; i++) emit("not.w", cat("[a1+", (2 * i), "]"));
    emit("add.w", "1,[a1]");
    for (int i = 1; i < words; i++) emit("adc.w", cat("0,[a1+", (2 * i), "]"));
}

void M16cCodegen::genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words) {
    genExpr(lhs);
    genExpr(rhs);
    const char *mnemonic = op == "&" ? "and.w" : op == "|" ? "or.w" : "xor.w";
    emit("stc", "sp,a1");
    for (int i = 0; i < words; i++) {
        std::string rhsOperand = "[a1+" + std::to_string(2 * i) + "]";
        std::string lhsOperand = "[a1+" + std::to_string(2 * words + 2 * i) + "]";
        emit(mnemonic, cat(rhsOperand, ",", lhsOperand));
    }
    emit("add.w", cat((2 * words), ",sp"));
}

// Compares most-significant word first; once a word differs, that
// comparison alone decides the result. Only the most significant word's
// comparison uses the signed jump when the type is signed - lower words,
// once reached, compare a pure magnitude.
void M16cCodegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned,
                                 int words) {
    genExpr(lhs);
    genExpr(rhs);
    emit("stc", "sp,a1");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "==" || op == "!=") {
        for (int i = words - 1; i >= 0; i--) {
            std::string lhsOperand = "[a1+" + std::to_string(2 * words + 2 * i) + "]";
            std::string rhsOperand = "[a1+" + std::to_string(2 * i) + "]";
            emit("cmp.w", cat(rhsOperand, ",", lhsOperand));
            emitJcc("jne", (op == "==" ? Lfalse : Ltrue));
        }
        emit("jmp", (op == "==" ? Ltrue : Lfalse));
    } else {
        std::string signedJ = op == "<" ? "jlt" : op == "<=" ? "jle" : op == ">" ? "jgt" : "jge";
        std::string unsignedJ = op == "<" ? "jltu" : op == "<=" ? "jleu" : op == ">" ? "jgtu" : "jgeu";
        for (int i = words - 1; i >= 0; i--) {
            std::string lhsOperand = "[a1+" + std::to_string(2 * words + 2 * i) + "]";
            std::string rhsOperand = "[a1+" + std::to_string(2 * i) + "]";
            std::string Lcontinue = newLabel();
            emit("cmp.w", cat(rhsOperand, ",", lhsOperand));
            emit("jeq", Lcontinue);
            bool useSigned = (i == words - 1) && !isUnsigned;
            emitJcc((useSigned ? signedJ : unsignedJ), Ltrue);
            emit("jmp", Lfalse);
            emitLabel(Lcontinue);
        }
        emit("jmp", Lfalse);  // every word equal
    }
    { emitLabel(Lfalse); emit("mov.w", "0,r0"); emit("jmp", Ldone); }
    { emitLabel(Ltrue); emit("mov.w", "1,r0"); }
    emitLabel(Ldone);
    emit("add.w", cat((4 * words), ",sp"));  // release both operand blocks
}

// SHL/SHA only shift one word (or the R2R0/R3R1 pair) at a time, so this
// loops one bit at a time, chaining the bit that crosses a word boundary
// through the carry flag via ROLC/RORC.
void M16cCodegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words) {
    genExpr(lhs);           // pushes `words` words
    emit("push.w", "r1");   // reserve a slot to stash the shift count
    genExpr(rhs);           // r0 = shift count (already promoted to a plain int)
    emit("mov.w", "r0,[sp]");
    emit("stc", "sp,a1");
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    { emit("cmp.w", "0,[a1]"); emitJcc("jeq", Ldone); }
    if (isLeft) {
        emit("fclr", "c");
        for (int i = 0; i < words; i++) emit("rolc.w", cat("[a1+", (2 + 2 * i), "]"));
    } else {
        if (isUnsigned) {
            emit("fclr", "c");
        } else {
            // Seed the carry from the top word's sign bit instead of clearing
            // it, so the first RORC rotates that sign bit back into the
            // vacated top bit.
            std::string topWord = "[a1+" + std::to_string(2 + 2 * (words - 1)) + "]";
            std::string Lneg = newLabel(), Lcdone = newLabel();
            { emit("cmp.w", cat("0,", topWord)); emit("jlt", Lneg); }
            { emit("fclr", "c"); emit("jmp", Lcdone); }
            { emitLabel(Lneg); emit("fset", "c"); }
            emitLabel(Lcdone);
        }
        for (int i = words - 1; i >= 0; i--) emit("rorc.w", cat("[a1+", (2 + 2 * i), "]"));
    }
    emit("add.w", "-1,[a1]");
    emit("jmp", Lloop);
    emitLabel(Ldone);
    emit("pop.w", "r1");  // discard the shift-count slot; the `words`-word result stays on top
}

// Not implemented: MUL.W/DIVU.W only widen one native word to two, and a
// multi-word multiply/divide routine isn't written for this target yet.
void M16cCodegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int) {
    err(lhs.line, "multiplying two 'long'/'long long' values isn't supported on this target yet - "
                  "see M16cCodegen.cpp's own genWideMul() comment");
    (void)rhs;
}

void M16cCodegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool, bool, int) {
    err(lhs.line, "dividing two 'long'/'long long' values isn't supported on this target yet - "
                  "see M16cCodegen.cpp's own genWideDivMod() comment");
    (void)rhs;
}

void M16cCodegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    if (!fromWide && !toWide) {
        genExpr(*e.lhs);  // r0
        if (widthOfType(to) == 1) extendR0l(to);
        return;
    }
    if (fromWide && !toWide) {
        int words = wordCountOf(from);
        genExpr(*e.lhs);           // pushes `words` words
        emit("mov.w", "[sp],r0");  // the low word is this type's own truncated value
        emit("add.w", cat((2 * words), ",sp"));
        if (widthOfType(to) == 1) extendR0l(to);
        return;
    }
    // The result's high words sit deepest on the stack, so the fill words go
    // in before the value's own words.
    if (!fromWide && toWide) {
        int toWords = wordCountOf(to);
        genExpr(*e.lhs);  // r0 = the native-width value, already correctly sign/zero-extended to 16 bits
        if (from.isUnsigned) {
            for (int i = 1; i < toWords; i++) emit("push.w", "0");
        } else {
            genSignFillWord();  // r1 = 0xFFFF if r0 is negative, else 0
            for (int i = 1; i < toWords; i++) emit("push.w", "r1");
        }
        emit("push.w", "r0");
        return;
    }
    // fromWide && toWide: the low words survive; the high ones are dropped or
    // sign/zero-filled. The kept words pass through r0..r3.
    int fromWords = wordCountOf(from);
    int toWords = wordCountOf(to);
    genExpr(*e.lhs);
    if (toWords == fromWords) return;
    int kept = std::min(fromWords, toWords);
    for (int i = 0; i < kept; i++) emit("pop.w", cat("r", i));
    if (toWords < fromWords) {
        emit("add.w", cat((2 * (fromWords - toWords)), ",sp"));
    } else {
        if (from.isUnsigned) {
            emit("mov.w", "0,a0");
        } else {
            emit("mov.w", cat("r", kept - 1, ",a0"));
            emit("sha.w", "-8,a0");
            emit("sha.w", "-7,a0");
        }
        for (int i = 0; i < toWords - fromWords; i++) emit("push.w", "a0");
    }
    for (int i = kept - 1; i >= 0; i--) emit("push.w", cat("r", i));
}

// EXTS.W sign-extends r0 into r2r0, leaving r0's sign fill in r2.
void M16cCodegen::genSignFillWord() {
    emit("exts.w", "r0");
    emit("mov.w", "r2,r1");
}

std::optional<std::string> M16cCodegen::assembleInProcess(const std::string &asmText,
                                                          const std::string &format) const {
    if (format == "raw") return assembleM16c(asmText);
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleM16cObject(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> M16cCodegen::debugMap(const std::string &asmText, const std::string &format,
                                                 const std::string &sourcePath) const {
    (void)format;
    return assembleM16cDebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> M16cCodegen::debugMapPreLink(const std::string &asmText,
                                                        const std::string &sourcePath) const {
    return assembleM16cDebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

// Only emits a marker when `debugMapEnabled_` (set via setDebugMapEnabled(),
// before generate() runs) and `line` actually differs from the last one
// emitted - see Pdp7Codegen.cpp's identical emitSourceLine().
void M16cCodegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
