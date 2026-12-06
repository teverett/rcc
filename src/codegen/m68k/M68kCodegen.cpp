#include "M68kCodegen.h"

#include <cstdint>
#include <tuple>
#include <stdexcept>

#include "M68kAssembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Initial A7, loaded by the reset exception from vector 0; well above the loaded program,
// growing down into unused RAM (tests/run_tests.sh gives the simulator 16MB).
constexpr uint32_t kInitialSP = 0x100000;

// `_start` sits right after the two-vector reset table at address 0.
constexpr uint32_t kStartAddress = 8;
}  // namespace

// A literal element is its decimal text; a symbol element is the referenced
// Slot's or Function's label, which `dl`/`#label` resolve to its address.
std::string M68kCodegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(static_cast<int32_t>(static_cast<uint32_t>(e.value)));
    return e.slot ? label(e.slot) : label(e.func);
}

void M68kCodegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType) {
    if (values.empty()) return;
    int w = widthOfType(elemType);
    // No 64-bit data directive: a `long long` literal element emits two dl's (low,
    // then high); a symbol element is always native-int width, so it still gets one dl.
    const char *directive = w == 1 ? "db" : w == 2 ? "dw" : "dl";
    std::ostringstream line;
    line << lbl << ": " << directive << " ";
    bool first = true;
    for (const auto &e : values) {
        if (w == 8 && !e.isSymbol) {
            auto v = static_cast<uint64_t>(e.value);
            if (!first) line << ", ";
            line << static_cast<int32_t>(static_cast<uint32_t>(v)) << ", "
                 << static_cast<int32_t>(static_cast<uint32_t>(v >> 32));
            first = false;
            continue;
        }
        if (!first) line << ", ";
        line << arrayElemText(e);
        first = false;
    }
    trailer_.push_back(line.str());
    // 68000 memory accesses need an even address (odd ones fault); only a `db`
    // array can leave the running offset odd, so pad it back to even here.
    if (w == 1 && (values.size() % 2) != 0) trailer_.push_back("db 0");
}

std::string M68kCodegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    // objectMode: no entry sequence is emitted here; M68kLinkerFactory/Sun2LinkerFactory
    // synthesizes one after linking, once main's address is resolvable. An object file's
    // base is org 0; placing it is the linker's job.
    emitRaw(objectMode || platform_ != Platform::Sun2 ? "org 0" : cat("org ", kSun2BaseAddress));
    emitRaw("");
    if (!objectMode && platform_ == Platform::Sun2) {
        // No reset vector table: on a Sun-2, address 0 upward is the PROM monitor's own
        // low-memory `sunromvec` jump table and workspace (src/rt/sun2/sun2.h), not a 68010
        // reset vector - see kSun2BaseAddress's own comment for why this starts elsewhere.
        // The monitor's `g <addr>` command enters a program with a JSR, leaving every
        // data/address register undefined (per the Sun-2 PROM manual's own description of
        // `g`), so SP is set explicitly here; `main`'s result sits in D0 and control returns
        // to the monitor with RTS instead of looping forever the way Plain's `halt:` does.
        emitLabel("_start");
        emit("move.l", cat("#", kSun2StackTop, ",sp"));
        emit("jsr", label(mainFn));
        emit("rts");
        emitRaw("");
    } else if (!objectMode && platform_ == Platform::Amiga) {
        // No reset vector table and no stack setup: AmigaDOS's own RunCommand allocates this
        // process its stack and enters the program's first hunk with a JSR, so A7 is already
        // valid on entry. `main`'s result in D0 becomes this program's DOS return code on RTS.
        emitLabel("_start");
        emit("jsr", label(mainFn));
        emit("rts");
        emitRaw("");
    } else if (!objectMode) {
        // Reset vector table: vector 0 (initial SSP), vector 1 (initial PC); the CPU's reset
        // exception loads A7 and PC from these directly.
        emit("dc.l", kInitialSP);
        emit("dc.l", kStartAddress);
        emitLabel("_start");
        // A7 is reloaded explicitly too: qemu-system-m68k's `-M none` board honors the PC half
        // of reset from vector 1 but not the A7 half.
        emit("move.l", cat("#", kInitialSP, ",sp"));
        emit("jsr", label(mainFn));
        // The result sits in D0 once execution reaches `halt`, a directly
        // inspectable register.
        emitLabel("halt");
        emit("bra", "halt");
        emitRaw("");
    }

    // --dump-asm wants one file per input, not one combined dump - see
    // Pdp7Codegen.cpp's own generate() for the pattern this mirrors
    // (tellp()-position ranges into code_, index ranges into trailer_,
    // sliced into perFileAsm_ at the end).
    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> trailerRanges;

    for (const auto &fb : prog.functionBodies) {
        size_t fCodeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, fCodeStart, static_cast<size_t>(code_.tellp())});
    }

    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        // An external global is never defined here; it's only referenced by name,
        // letting the assembler defer it to a relocation.
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t gTrailerStart = trailer_.size();
        const std::string lbl = label(slot.get());
        if (isAggregateValue(slot->type)) {
            // No struct/union initializer exists in this subset, so this
            // (whether a single aggregate or an array of them - checked
            // ahead of the plain-array branch below, since arraySize > 0
            // means an element count here, not a scalar array of
            // slot->type) is always zero-filled; reuses declareArray's own
            // element-list emission rather than the 1/2/4/8-bucketed logic
            // below, which doesn't cover every struct size.
            int count = std::max(slot->arraySize, 1) * slot->type.structSize;
            declareArray(lbl, std::vector<ir::ArrayInitElem>(count), Type{BaseType::Char, false});
        } else if (slot->arraySize > 0) {
            declareArray(lbl, slot->arrayInit, slot->type);
        } else {
            long v = slot->hasInit ? slot->initValue : 0;
            int w = widthOfType(slot->type);
            if (w == 8) {
                auto uv = static_cast<uint64_t>(v);
                trailer_.push_back(lbl + ": dl " + std::to_string(static_cast<int32_t>(static_cast<uint32_t>(uv))) +
                                    ", " + std::to_string(static_cast<int32_t>(static_cast<uint32_t>(uv >> 32))) +
                                    "  ; " + slot->sourceName);
            } else {
                const char *directive = w == 1 ? "db" : w == 2 ? "dw" : "dl";
                trailer_.push_back(lbl + ": " + directive + " " + std::to_string(v) + "  ; " + slot->sourceName);
                if (w == 1) trailer_.push_back("db 0");  // keep the running offset even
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

std::map<std::string, std::string> M68kCodegen::perFileAsm() const { return perFileAsm_; }

void M68kCodegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    // `link a6,#-N` pushes the caller's a6, points this call's a6 at it, and
    // reserves N bytes of locals below it.
    emit("link", cat("a6,#", (-fn.func->frameSize)));

    genStmt(*fn.body);

    emit("unlk", "a6");
    emit("rts");
    emitRaw("");
}

void M68kCodegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            if (isWide(s.cond->type)) emit("or.l", "d1,d0");
            emit("tst.l", "d0");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("beq", (s.elseStmt ? Lelse : Ldone));
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("bra", Ldone);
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
            if (isWide(s.cond->type)) emit("or.l", "d1,d0");
            emit("tst.l", "d0");
            emit("beq", Lend);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("bra", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("bra", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("bra", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            emit("unlk", "a6");
            emit("rts");
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                storeOperand(addr(s.declSlot), addr(s.declSlot, 4), s.declSlot->type);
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
            // `__asmline` lets M68kAssembler.cpp report an error inside the block against its
            // C source line (the block's first text line is on s.line).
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
            emit("bra", irLabel(s.labelId));
            return;
        }
    }
}

void M68kCodegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                auto v = static_cast<uint64_t>(e.intValue);
                emitLoadImm(static_cast<int32_t>(static_cast<uint32_t>(v)), "d0");
                emitLoadImm(static_cast<int32_t>(static_cast<uint32_t>(v >> 32)), "d1");
                return;
            }
            emitLoadImm(static_cast<int32_t>(static_cast<uint32_t>(e.intValue)), "d0");
            return;
        }
        case ir::ExprKind::Var: {
            loadOperand(operandOf(e.slot), operandOf(e.slot, 4), e.slot->type);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {  // slot[idx] = rhs
                genIndexAddr(e.slot, *e.lhs);  // a0 = target address
                emit("move.l", "a0,-(sp)");
                genExpr(*e.rhs);
                emit("move.l", "(sp)+,a0");
                storeIndirect(e.slot->type);
                return;
            }
            genExpr(*e.rhs);
            storeOperand(operandOf(e.slot), operandOf(e.slot, 4), e.slot->type);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            // Stores at e.type's width/signedness: the pointee type, or a plain
            // int word for untyped-int-as-address.
            genExpr(*e.lhs);  // d0 = pointer value
            emit("move.l", "d0,a0");
            emit("move.l", "a0,-(sp)");
            genExpr(*e.rhs);
            emit("move.l", "(sp)+,a0");
            storeIndirect(e.type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);  // a0 = address
                genCompoundThroughA0(e);
                return;
            }
            // operandOf(slot) is a stable frame/absolute operand, so no address
            // needs preserving across rhs's evaluation.
            std::string mem = operandOf(e.slot);
            genExpr(*e.rhs);  // d0 = rhs
            emit("move.l", "d0,d1");
            loadOperand(mem, "", e.type);  // d0 = old
            if (e.yieldOld) emit("move.l", "d0,-(sp)");
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowD0To(e.type);
            storeOperand(mem, "", e.type);
            if (e.yieldOld) emit("move.l", "(sp)+,d0");
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);  // d0 = pointer value
            emit("move.l", "d0,a0");  // a0 = address
            genCompoundThroughA0(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            if (isWide(e.lhs->type)) emit("or.l", "d1,d0");
            emit("tst.l", "d0");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("beq", Lelse);
            genExpr(*e.rhs);
            emit("bra", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                genExpr(*e.rhs);
                if (isWide(e.rhs->type)) {
                    genNegate64();
                } else {
                    emit("neg.l", "d0");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                // Loads at e.type's width/signedness (see DerefAssign above).
                genExpr(*e.rhs);  // d0 = pointer value
                emit("move.l", "d0,a0");
                loadIndirect(e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("not.l", "d0");
                if (isWide(e.rhs->type)) emit("not.l", "d1");
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            // Arguments are pushed right-to-left so param 0 ends up closest to the
            // return address; the caller pops them with `addq`/`adda` afterward
            // (cdecl-style). Each argument reserves at least one native int; a wide
            // argument pushes its high word first so its low word lands at the
            // lower address, matching a wide Param's layout.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("move.l", "d1,-(sp)");
                    emit("move.l", "d0,-(sp)");
                    totalBytes += 8;
                } else {
                    emit("move.l", "d0,-(sp)");
                    totalBytes += 4;
                }
            }
            emit("jsr", label(e.func));
            if (totalBytes > 0 && totalBytes <= 8) emit("addq.l", cat("#", totalBytes, ",sp"));
            if (totalBytes > 8) emit("adda.l", cat("#", totalBytes, ",sp"));
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same stack-pushed arguments as the Call case above, pushed
            // first - the callee's own entry address is evaluated LAST,
            // after every argument, since genExpr() uses d0/d1 as scratch
            // and would otherwise clobber it before the jump.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("move.l", "d1,-(sp)");
                    emit("move.l", "d0,-(sp)");
                    totalBytes += 8;
                } else {
                    emit("move.l", "d0,-(sp)");
                    totalBytes += 4;
                }
            }
            // `jsr (a0)` calls through whatever address a0 holds.
            genExpr(*e.lhs);  // d0 = the callee's own entry address
            emit("move.l", "d0,a0");
            emit("jsr", "(a0)");
            if (totalBytes > 0 && totalBytes <= 8) emit("addq.l", cat("#", totalBytes, ",sp"));
            if (totalBytes > 8) emit("adda.l", cat("#", totalBytes, ",sp"));
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            // No vector table is set up, so there's nothing for ion/iof to
            // meaningfully toggle; treated as a no-op.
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

// A0 holds the computed address. For an array (slot->arraySize > 0), the base is a
// compile-time-known address, and both a Global and a Local array's elements sit
// at increasing addresses as the index increases. Otherwise `slot` is a plain
// pointer variable, so the base comes from reading its stored value.
void M68kCodegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);  // d0 = index
    // d0 *= element width, via repeated doubling, or a real multiply for a
    // non-power-of-two width (a struct's).
    int doublings = elemDoublings(slot->type);
    if (doublings >= 0) {
        for (int i = 0; i < doublings; i++) emit("add.l", "d0,d0");
    } else {
        scaleIndexByWidth(slot->type);
    }
    if (slot->arraySize > 0) {
        if (slot->kind == ir::SlotKind::Global) {
            emit("lea", cat(label(slot), ",a0"));
            emit("adda.l", "d0,a0");
        } else {
            emit("lea", cat(addr(slot), ",a0"));
            emit("adda.l", "d0,a0");
        }
    } else {
        emit("move.l", cat(operandOf(slot), ",a0"));
        emit("adda.l", "d0,a0");
    }
}

void M68kCodegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") { emit("add.l", "d1,d0"); return; }
    if (op == "-") { emit("sub.l", "d1,d0"); return; }
    // MULS.W/MULU.W Dn,Dn: 16-bit operands in, correct 32-bit product out.
    if (op == "*") { emitMul32(); return; }
    if (op == "&") { emit("and.l", "d1,d0"); return; }
    if (op == "|") { emit("or.l", "d1,d0"); return; }
    // EOR.L Dn,<ea>: d1 is the source, d0 the destination.
    if (op == "^") { emit("eor.l", "d1,d0"); return; }
    if (op == "<<" || op == ">>") {
        emit((op == "<<" ? "lsl.l" : (isUnsigned ? "lsr.l" : "asr.l")), "d1,d0");
        return;
    }
    // "/" or "%": d0 = old value (dividend), d1 = divisor. `type` itself only forces unsigned
    // division when it's already int-rank-or-wider - a *narrower* unsigned type promotes to
    // plain signed `int` first.
    emit("move.l", "d1,d5");
    emit("move.l", "d0,d1");
    emit("move.l", "d5,d0");
    emitDivMod32((isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned);
    emit("move.l", cat((op == "%" ? "d2" : "d3"), ",d0"));
}

// A0 must hold the resolved address on entry; it's stashed on the stack across
// e.rhs's evaluation since that can recursively clobber every register.
void M68kCodegen::genCompoundThroughA0(const ir::Expr &e) {
    emit("move.l", "a0,-(sp)");
    genExpr(*e.rhs);              // d0 = rhs
    emit("move.l", "d0,d1");  // d1 = rhs, held across the a0 reload below
    emit("move.l", "(sp)+,a0");  // a0 = address
    loadIndirect(e.type);             // d0 = old
    if (e.yieldOld) emit("move.l", "d0,-(sp)");
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));         // d0 = new (raw)
    narrowD0To(e.type);
    if (e.yieldOld) {
        emit("move.l", "d0,d2");  // d2 = new
        emit("move.l", "(sp)+,d0");  // d0 = old
        emit("move.l", "d0,d3");  // d3 = old, preserved across the store below
        emit("move.l", "d2,d0");  // d0 = new (storeIndirect always stores from d0)
        storeIndirect(e.type);               // a0 still addresses the target (e.type is never wide)
        emit("move.l", "d3,d0");  // d0 = old (final result)
    } else {
        storeIndirect(e.type);  // d0 already = new; a0 still addresses the target
    }
}

// Stores each initializer value directly into its frame slot (unlike a Global
// array's static declareArray()); MOVE accepts an immediate/label source straight
// into a frame-relative destination, one instruction per element.
void M68kCodegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        int byteOffset = static_cast<int>(i) * w;
        if (w == 8 && !elem.isSymbol) {
            auto v = static_cast<uint64_t>(elem.value);
            emit("move.l", cat("#", static_cast<int32_t>(static_cast<uint32_t>(v)), ",", addr(slot, byteOffset)));
            emit("move.l", cat("#", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)), ",", addr(slot, byteOffset + 4)));
            continue;
        }
        const char *mnemonic = w == 1 ? "move.b" : w == 2 ? "move.w" : "move.l";
        emit(mnemonic, cat("#", arrayElemText(elem), ",", addr(slot, byteOffset)));
    }
}

void M68kCodegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadIndirect(e.slot->type);
}

void M68kCodegen::narrowD0To(Type to) {
    int w = widthOfType(to);
    if (w == 1) {
        emit("ext.w", "d0");
        emit("ext.l", "d0");
        if (to.isUnsigned) emit("and.l", "#255,d0");
    } else if (w == 2) {
        emit("ext.l", "d0");
        if (to.isUnsigned) emit("and.l", "#65535,d0");
    }
    // 4 bytes: nothing to do. 8 bytes never reaches here.
}

void M68kCodegen::loadOperand(const std::string &mem, const std::string &highMem, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("move.b", cat(mem, ",d0"));
        if (type.isUnsigned) {
            emit("and.l", "#255,d0");
        } else {
            emit("ext.w", "d0");
            emit("ext.l", "d0");
        }
    } else if (w == 2) {
        emit("move.w", cat(mem, ",d0"));
        if (type.isUnsigned) {
            emit("and.l", "#65535,d0");
        } else {
            emit("ext.l", "d0");
        }
    } else if (w == 4) {
        emit("move.l", cat(mem, ",d0"));
    } else {  // 8 - long long: D0:D1 (lo:hi)
        emit("move.l", cat(mem, ",d0"));
        emit("move.l", cat(highMem, ",d1"));
    }
}

void M68kCodegen::storeOperand(const std::string &mem, const std::string &highMem, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("move.b", cat("d0,", mem));
    } else if (w == 2) {
        emit("move.w", cat("d0,", mem));
    } else if (w == 4) {
        emit("move.l", cat("d0,", mem));
    } else {  // 8
        emit("move.l", cat("d0,", mem));
        emit("move.l", cat("d1,", highMem));
    }
}

// A0 already holds the effective address. The wide case bumps A0 by 4 between
// the low and high word.
void M68kCodegen::loadIndirect(Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("move.b", "(a0),d0");
        if (type.isUnsigned) {
            emit("and.l", "#255,d0");
        } else {
            emit("ext.w", "d0");
            emit("ext.l", "d0");
        }
    } else if (w == 2) {
        emit("move.w", "(a0),d0");
        if (type.isUnsigned) {
            emit("and.l", "#65535,d0");
        } else {
            emit("ext.l", "d0");
        }
    } else if (w == 4) {
        emit("move.l", "(a0),d0");
    } else {  // 8
        emit("move.l", "(a0),d0");
        emit("addq.l", "#4,a0");
        emit("move.l", "(a0),d1");
    }
}

void M68kCodegen::storeIndirect(Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("move.b", "d0,(a0)");
    } else if (w == 2) {
        emit("move.w", "d0,(a0)");
    } else if (w == 4) {
        emit("move.l", "d0,(a0)");
    } else {  // 8
        emit("move.l", "d0,(a0)");
        emit("addq.l", "#4,a0");
        emit("move.l", "d1,(a0)");
    }
}

// Only real work is crossing the int/long long boundary, or re-truncating a
// narrower target; narrower operands are already promoted by IRBuilder.
void M68kCodegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    genExpr(*e.lhs);  // d0, or d0:d1 if fromWide
    if (fromWide && !toWide) {
        narrowD0To(to);  // d1 is simply discarded
    } else if (!fromWide && toWide) {
        if (from.isUnsigned) {
            emit("moveq", "#0,d1");
        } else {
            // 68000 has no cdq-equivalent, so sign-extend D0 into D1 by
            // arithmetic-shifting a copy right 31 bits, leaving D1 all-0s or all-1s.
            emit("move.l", "d0,d1");
            emit("moveq", "#31,d2");
            emit("asr.l", "d2,d1");
        }
    } else if (!fromWide && !toWide) {
        narrowD0To(to);
    }
    // fromWide && toWide: the bit pattern is already correct, nothing
    // to do.
}

// Evaluates both operands into D0:D1, stashing lhs on the stack while rhs
// evaluates, then ripples carry/borrow across the word pair with ADDX/SUBX.
void M68kCodegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd) {
    genExpr(lhs);  // d0:d1 = lhs
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");  // stack (top->bottom): lhs_lo, lhs_hi
    genExpr(rhs);                              // d0:d1 = rhs
    emit("move.l", "d0,d2");
    emit("move.l", "d1,d3");  // d2=rhs_lo, d3=rhs_hi
    emit("move.l", "(sp)+,d0");
    emit("move.l", "(sp)+,d1");  // d0=lhs_lo, d1=lhs_hi
    if (isAdd) {
        emit("add.l", "d2,d0");
        emit("addx.l", "d3,d1");
    } else {
        emit("sub.l", "d2,d0");
        emit("subx.l", "d3,d1");
    }
}

// 68000 has no 32x32 hardware multiply, so this is a full 64-bit shift-and-add
// multiply, one bit at a time. Two's-complement multiplication is sign-agnostic at
// the bit-pattern level, so no sign handling is needed (unlike genWideDivMod()).
// Scratch block at (a0): +0/4 multiplicand, +8/12 multiplier, +16/20 result.
// Leaves the result in D0(lo):D1(hi).
void M68kCodegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");  // mcand_hi, mcand_lo (lo on top)
    genExpr(rhs);
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");  // mplier_hi, mplier_lo (lo on top)
    emit("suba.l", "#24,sp");
    emit("move.l", "sp,a0");
    emit("move.l", "32(a0),d0");
    emit("move.l", "d0,0(a0)");  // mcand_lo
    emit("move.l", "36(a0),d0");
    emit("move.l", "d0,4(a0)");  // mcand_hi
    emit("move.l", "24(a0),d0");
    emit("move.l", "d0,8(a0)");  // mplier_lo
    emit("move.l", "28(a0),d0");
    emit("move.l", "d0,12(a0)");  // mplier_hi
    emit("moveq", "#0,d0");
    emit("move.l", "d0,16(a0)");
    emit("move.l", "d0,20(a0)");  // result = 0
    emit("moveq", "#1,d3");
    emit("moveq", "#31,d6");  // fixed shift-count registers
    std::string Lloop = newLabel(), Ldone = newLabel(), LnoAdd = newLabel();
    emit("moveq", "#64,d1");  // loop counter
    emitLabel(Lloop);
    emit("tst.l", "d1");
    emit("beq", Ldone);
    emit("sub.l", "#1,d1");

    // if multiplier's bit 0 is set, result += multiplicand (ADD/ADDX ripple-carry).
    emit("move.l", "8(a0),d0");
    emit("and.l", "#1,d0");
    emit("tst.l", "d0");
    emit("beq", LnoAdd);
    emit("move.l", "16(a0),d0");
    emit("move.l", "0(a0),d2");
    emit("add.l", "d2,d0");
    emit("move.l", "d0,16(a0)");
    emit("move.l", "20(a0),d0");
    emit("move.l", "4(a0),d2");
    emit("addx.l", "d2,d0");
    emit("move.l", "d0,20(a0)");
    emitLabel(LnoAdd);

    // multiplicand <<= 1: ADD.L Dn,Dn doubles Dn and sets the carry from bit 31;
    // ADDX.L folds that carry into the high word, a 64-bit shift in two instructions.
    emit("move.l", "0(a0),d0");
    emit("add.l", "d0,d0");
    emit("move.l", "d0,0(a0)");
    emit("move.l", "4(a0),d0");
    emit("addx.l", "d0,d0");
    emit("move.l", "d0,4(a0)");

    // multiplier >>= 1: the high word's outgoing bit 0 is carried into the low
    // word's new bit 31 by hand.
    emit("move.l", "12(a0),d4");  // d4 = mplier_hi (before shifting)
    emit("move.l", "d4,d0");
    emit("lsr.l", "d3,d0");
    emit("move.l", "d0,12(a0)");  // mplier_hi >>= 1
    emit("and.l", "#1,d4");
    emit("lsl.l", "d6,d4");  // d4 = (old mplier_hi & 1) << 31
    emit("move.l", "8(a0),d0");
    emit("lsr.l", "d3,d0");
    emit("or.l", "d4,d0");
    emit("move.l", "d0,8(a0)");

    emit("bra", Lloop);
    emitLabel(Ldone);
    emit("move.l", "16(a0),d0");
    emit("move.l", "20(a0),d1");  // d0:d1 = result
    emit("adda.l", "#40,sp");  // release the 6-word scratch block and the 4 earlier stashed operand words
}

void M68kCodegen::genNegate64() {
    emit("not.l", "d0");
    emit("not.l", "d1");
    emit("moveq", "#0,d2");
    emit("add.l", "#1,d0");
    emit("addx.l", "d2,d1");
}

// Bit-serial shift/compare/subtract long division via a0 over a 9-word scratch
// block, with a signed-magnitude wrapper.
void M68kCodegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");  // lhs_hi, lhs_lo (lhs_lo on top)
    genExpr(rhs);
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");  // rhs_hi, rhs_lo (rhs_lo on top)
    emit("suba.l", "#36,sp");
    emit("move.l", "sp,a0");
    // Fetch the stashed operands from just above the scratch block.
    emit("move.l", "44(a0),d0");
    emit("move.l", "d0,0(a0)");  // n_lo = lhs_lo
    emit("move.l", "48(a0),d0");
    emit("move.l", "d0,4(a0)");  // n_hi = lhs_hi
    emit("move.l", "36(a0),d0");
    emit("move.l", "d0,8(a0)");  // d_lo = rhs_lo
    emit("move.l", "40(a0),d0");
    emit("move.l", "d0,12(a0)");  // d_hi = rhs_hi
    emit("moveq", "#0,d0");
    emit("move.l", "d0,16(a0)");
    emit("move.l", "d0,20(a0)");  // r = 0
    emit("move.l", "d0,24(a0)");
    emit("move.l", "d0,28(a0)");  // q = 0
    emit("moveq", "#64,d0");
    emit("move.l", "d0,32(a0)");  // 64 iterations

    // d6/d7 hold fixed shift counts (1 and 31) for the whole routine; an
    // immediate count only reaches 1-8.
    emit("moveq", "#1,d6");
    emit("moveq", "#31,d7");

    std::string LskipNegN = newLabel(), LskipNegD = newLabel();
    if (!isUnsigned) {
        // lhsSign/rhsSign reuse 36(a0)/40(a0) (the rhs staging words, already
        // copied out and not needed again).
        emit("move.l", "4(a0),d0");
        emit("lsr.l", "d7,d0");
        emit("move.l", "d0,36(a0)");  // lhsSign
        emit("move.l", "12(a0),d0");
        emit("lsr.l", "d7,d0");
        emit("move.l", "d0,40(a0)");  // rhsSign
        emit("move.l", "36(a0),d0");
        emit("tst.l", "d0");
        emit("beq", LskipNegN);
        emit("move.l", "0(a0),d0");
        emit("move.l", "4(a0),d1");
        genNegate64();
        emit("move.l", "d0,0(a0)");
        emit("move.l", "d1,4(a0)");
        emitLabel(LskipNegN);
        emit("move.l", "40(a0),d0");
        emit("tst.l", "d0");
        emit("beq", LskipNegD);
        emit("move.l", "8(a0),d0");
        emit("move.l", "12(a0),d1");
        genNegate64();
        emit("move.l", "d0,8(a0)");
        emit("move.l", "d1,12(a0)");
        emitLabel(LskipNegD);
    }

    std::string Lloop = newLabel(), Ldone = newLabel();
    std::string LhiDiff = newLabel(), LsubYes = newLabel(), LsubNo = newLabel(), LshiftQ = newLabel();
    emitLabel(Lloop);
    emit("move.l", "32(a0),d0");
    emit("tst.l", "d0");
    emit("beq", Ldone);
    emit("sub.l", "#1,d0");
    emit("move.l", "d0,32(a0)");

    // n <<= 1 (0-filled), capturing its own old top bit into d1.
    emit("move.l", "4(a0),d0");
    emit("lsr.l", "d7,d0");
    emit("move.l", "d0,d1");  // d1 = n's old top bit
    emit("move.l", "0(a0),d0");
    emit("lsr.l", "d7,d0");
    emit("move.l", "d0,d2");  // d2 = n_lo's old top bit
    emit("move.l", "0(a0),d0");
    emit("lsl.l", "d6,d0");
    emit("move.l", "d0,0(a0)");
    emit("move.l", "4(a0),d0");
    emit("lsl.l", "d6,d0");
    emit("or.l", "d2,d0");
    emit("move.l", "d0,4(a0)");

    // r = (r << 1) | (n's old top bit, already in d1).
    emit("move.l", "16(a0),d0");
    emit("lsr.l", "d7,d0");
    emit("move.l", "d0,d3");  // d3 = r_lo's old top bit
    emit("move.l", "16(a0),d0");
    emit("lsl.l", "d6,d0");
    emit("or.l", "d1,d0");
    emit("move.l", "d0,16(a0)");
    emit("move.l", "20(a0),d0");
    emit("lsl.l", "d6,d0");
    emit("or.l", "d3,d0");
    emit("move.l", "d0,20(a0)");

    // if (r >= d) { r -= d; quotient bit = 1 }, always an unsigned magnitude
    // compare (n/d already negated to non-negative above).
    emit("move.l", "20(a0),d0");
    emit("move.l", "12(a0),d1");
    emit("cmp.l", "d1,d0");
    emit("bne", LhiDiff);
    emit("move.l", "16(a0),d0");
    emit("move.l", "8(a0),d1");
    emit("cmp.l", "d1,d0");
    emit("bcc", LsubYes);
    emit("bra", LsubNo);
    emitLabel(LhiDiff);
    emit("bcc", LsubYes);
    emit("bra", LsubNo);
    emitLabel(LsubYes);
    emit("move.l", "16(a0),d0");
    emit("move.l", "8(a0),d1");
    emit("sub.l", "d1,d0");
    emit("move.l", "d0,16(a0)");
    emit("move.l", "20(a0),d0");
    emit("move.l", "12(a0),d1");
    emit("subx.l", "d1,d0");
    emit("move.l", "d0,20(a0)");
    emit("moveq", "#1,d5");
    emit("bra", LshiftQ);
    emitLabel(LsubNo);
    emit("moveq", "#0,d5");
    emitLabel(LshiftQ);

    // q = (q << 1) | quotient bit (in d5).
    emit("move.l", "24(a0),d0");
    emit("lsr.l", "d7,d0");
    emit("move.l", "d0,d2");  // d2 = q_lo's old top bit
    emit("move.l", "24(a0),d0");
    emit("lsl.l", "d6,d0");
    emit("or.l", "d5,d0");
    emit("move.l", "d0,24(a0)");
    emit("move.l", "28(a0),d0");
    emit("lsl.l", "d6,d0");
    emit("or.l", "d2,d0");
    emit("move.l", "d0,28(a0)");
    emit("bra", Lloop);

    emitLabel(Ldone);
    if (!isUnsigned) {
        // Quotient is negative iff the operands' signs differed; the
        // remainder always takes the dividend's (lhs) own sign.
        std::string LskipNegQ = newLabel(), LskipNegR = newLabel();
        emit("move.l", "36(a0),d5");
        emit("move.l", "40(a0),d0");
        emit("eor.l", "d5,d0");
        emit("tst.l", "d0");
        emit("beq", LskipNegQ);
        emit("move.l", "24(a0),d0");
        emit("move.l", "28(a0),d1");
        genNegate64();
        emit("move.l", "d0,24(a0)");
        emit("move.l", "d1,28(a0)");
        emitLabel(LskipNegQ);
        emit("move.l", "36(a0),d0");
        emit("tst.l", "d0");
        emit("beq", LskipNegR);
        emit("move.l", "16(a0),d0");
        emit("move.l", "20(a0),d1");
        genNegate64();
        emit("move.l", "d0,16(a0)");
        emit("move.l", "d1,20(a0)");
        emitLabel(LskipNegR);
    }
    emit("move.l", "24(a0),d0");
    emit("move.l", "28(a0),d1");  // d0:d1 = quotient
    emit("move.l", "16(a0),d2");
    emit("move.l", "20(a0),d3");  // d2:d3 = remainder
    emit("adda.l", "#52,sp");  // release the 9-word scratch block and the 4 earlier stashed operand words
    if (wantRemainder) {
        emit("move.l", "d2,d0");
        emit("move.l", "d3,d1");
    }
}

// No native instruction shifts more than 32 bits at once, so this is a counted
// loop of 1-bit shifts, carrying the crossing bit by hand.
void M68kCodegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");
    genExpr(rhs);                   // d0 = shift count (already promoted to a plain int)
    emit("move.l", "d0,d2");  // d2 = remaining count
    emit("move.l", "(sp)+,d0");
    emit("move.l", "(sp)+,d1");  // d0:d1 restored = the value being shifted (lo:hi)
    emit("moveq", "#1,d6");
    emit("moveq", "#31,d7");  // fixed shift counts; an immediate count only reaches 1-8
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("tst.l", "d2");
    emit("beq", Ldone);
    emit("sub.l", "#1,d2");
    if (isLeft) {
        emit("move.l", "d0,d3");
        emit("lsr.l", "d7,d3");  // d3 = d0's old top bit
        emit("lsl.l", "d6,d1");
        emit("or.l", "d3,d1");
        emit("lsl.l", "d6,d0");
    } else {
        emit("move.l", "d1,d3");
        emit("lsl.l", "d7,d3");  // d3 = (d1&1)<<31
        emit("lsr.l", "d6,d0");
        emit("or.l", "d3,d0");
        emit((isUnsigned ? "lsr.l" : "asr.l"), "d6,d1");
    }
    emit("bra", Lloop);
    emitLabel(Ldone);
}

// Compares high words first (signed/unsigned per isUnsigned, since that's where
// the sign bit lives); only if equal does the low word matter, always as an
// unsigned compare.
void M68kCodegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    genExpr(lhs);
    emit("move.l", "d1,-(sp)");
    emit("move.l", "d0,-(sp)");
    genExpr(rhs);
    emit("move.l", "d0,d2");
    emit("move.l", "d1,d3");  // d2:d3 = rhs (lo:hi)
    emit("move.l", "(sp)+,d0");
    emit("move.l", "(sp)+,d1");  // d0:d1 = lhs (lo:hi)
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "==" || op == "!=") {
        const char *onEqual = op == "==" ? "1" : "0";
        const char *onDiffer = op == "==" ? "0" : "1";
        emit("cmp.l", "d2,d0");
        emit("bne", Lfalse);
        emit("cmp.l", "d3,d1");
        emit("bne", Lfalse);
        emit("moveq", cat("#", onEqual, ",d0"));
        emit("bra", Ldone);
        emitLabel(Lfalse);
        emit("moveq", cat("#", onDiffer, ",d0"));
        emitLabel(Ldone);
        return;
    }
    std::string signedBcc = op == "<" ? "blt" : op == "<=" ? "ble" : op == ">" ? "bgt" : "bge";
    std::string unsignedBcc = op == "<" ? "bcs" : op == "<=" ? "bls" : op == ">" ? "bhi" : "bcc";
    std::string hiBcc = isUnsigned ? unsignedBcc : signedBcc;
    std::string LhiDiff = newLabel();
    emit("cmp.l", "d3,d1");
    emit("bne", LhiDiff);
    emit("cmp.l", "d2,d0");
    emit(unsignedBcc, Ltrue);
    emit("bra", Lfalse);
    emitLabel(LhiDiff);
    emit(hiBcc, Ltrue);
    emit("bra", Lfalse);
    emitLabel(Lfalse);
    emit("moveq", "#0,d0");
    emit("bra", Ldone);
    emitLabel(Ltrue);
    emit("moveq", "#1,d0");
    emitLabel(Ldone);
}

void M68kCodegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        emit("lea", cat(operandOf(operand.slot), ",a0"));
        emit("move.l", "a0,d0");
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("move.l", "a0,d0");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("lea", cat(label(operand.func), ",a0"));
        emit("move.l", "a0,d0");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void M68kCodegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    // Operands already share one common type via IRBuilder's usual-arithmetic-
    // conversion pass, except shift (only LHS's type matters) and &&/||
    // (width-independent).
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAdd(*e.lhs, *e.rhs, op == "+");
            return;
        }
        genExpr(*e.lhs);
        emit("move.l", "d0,-(sp)");
        genExpr(*e.rhs);
        emit("move.l", "(sp)+,d1");  // d1 = lhs, d0 = rhs
        if (op == "+") {
            emit("add.l", "d1,d0");  // d0 = d0 + d1 = rhs + lhs
        } else {
            emit("sub.l", "d0,d1");  // d1 = d1 - d0 = lhs - rhs
            emit("move.l", "d1,d0");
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
        const char *insn = op == "&" ? "and.l" : op == "|" ? "or.l" : "eor.l";
        if (wide) {
            genExpr(*e.lhs);
            emit("move.l", "d1,-(sp)");
            emit("move.l", "d0,-(sp)");
            genExpr(*e.rhs);
            emit("move.l", "d0,d2");
            emit("move.l", "d1,d3");
            emit("move.l", "(sp)+,d0");
            emit("move.l", "(sp)+,d1");
            emit(insn, "d2,d0");
            emit(insn, "d3,d1");
            return;
        }
        genExpr(*e.lhs);
        emit("move.l", "d0,-(sp)");
        genExpr(*e.rhs);
        emit("move.l", "(sp)+,d1");  // d1 = lhs, d0 = rhs
        // EOR's source/dest convention still gives the right result since this op
        // is commutative.
        emit(insn, "d1,d0");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
            return;
        }
        genExpr(*e.lhs);
        emit("move.l", "d0,-(sp)");
        genExpr(*e.rhs);
        emit("move.l", "d0,d1");  // d1 = shift count
        emit("move.l", "(sp)+,d0");  // d0 = value to shift
        const char *insn = op == "<<" ? "lsl.l" : (isUnsigned ? "lsr.l" : "asr.l");
        emit(insn, "d1,d0");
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

void M68kCodegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("move.l", "d0,-(sp)");
    genExpr(rhs);
    emit("move.l", "(sp)+,d1");
    emitMul32();
}

void M68kCodegen::emitMul32() {
    emit("move.l", "d0,d2");
    emit("swap", "d2");
    emit("mulu.w", "d1,d2");  // d2 = hi(d0) * lo(d1)
    emit("move.l", "d1,d3");
    emit("swap", "d3");
    emit("mulu.w", "d0,d3");  // d3 = hi(d1) * lo(d0)
    emit("add.w", "d3,d2");
    emit("swap", "d2");
    emit("clr.w", "d2");      // d2 = cross terms << 16
    emit("mulu.w", "d1,d0");  // d0 = lo(d0) * lo(d1)
    emit("add.l", "d2,d0");
}

void M68kCodegen::emitLoadImm(int32_t v, const std::string &reg) {
    if (v >= -128 && v <= 127) {
        emit("moveq", cat("#", v, ",", reg));
    } else {
        emit("move.l", cat("#", v, ",", reg));
    }
}

// `int`/`long` are 32 bits here, wider than DIVS.W/DIVU.W's 32/16
// divide with a 16-bit quotient, so division is a bit-serial loop
// (emitDivMod32()).
void M68kCodegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("move.l", "d0,-(sp)");
    genExpr(rhs);
    emit("move.l", "(sp)+,d1");  // d1 = lhs (dividend), d0 = rhs (divisor)
    emitDivMod32(isUnsigned);
    emit("move.l", cat((wantRemainder ? "d2" : "d3"), ",d0"));
}

// Restoring shift-subtract division, one quotient bit per iteration.
// The remainder's own top bit is checked before each shift: if set,
// the shifted value exceeds 32 bits and so exceeds the divisor, and
// the subtraction's modular result is still exact. Signed operands
// are divided as magnitudes; the quotient is negated when the signs
// differ and the remainder takes the dividend's sign.
void M68kCodegen::emitDivMod32(bool isUnsigned) {
    emit("move.l", "a0,-(sp)");  // a compound assignment's target address
    emit("moveq", "#1,d6");
    emit("moveq", "#31,d7");
    std::string LskipN = newLabel(), LskipD = newLabel();
    if (!isUnsigned) {
        emit("move.l", "d1,d5");
        emit("lsr.l", "d7,d5");
        emit("move.l", "d5,-(sp)");  // dividend sign
        emit("move.l", "d0,d5");
        emit("lsr.l", "d7,d5");
        emit("move.l", "d5,-(sp)");  // divisor sign
        emit("move.l", "sp,a0");  // 0(a0) divisor sign, 4(a0) dividend sign
        emit("move.l", "4(a0),d5");
        emit("tst.l", "d5");
        emit("beq", LskipN);
        emit("not.l", "d1");
        emit("add.l", "#1,d1");
        emitLabel(LskipN);
        emit("move.l", "0(a0),d5");
        emit("tst.l", "d5");
        emit("beq", LskipD);
        emit("not.l", "d0");
        emit("add.l", "#1,d0");
        emitLabel(LskipD);
    }
    std::string Lloop = newLabel(), Ldone = newLabel(), Lsub = newLabel(), Lnext = newLabel();
    emit("moveq", "#0,d2");
    emit("moveq", "#0,d3");
    emit("moveq", "#32,d4");
    emitLabel(Lloop);
    emit("tst.l", "d4");
    emit("beq", Ldone);
    emit("sub.l", "#1,d4");
    emit("move.l", "d1,d5");
    emit("lsr.l", "d7,d5");
    emit("lsl.l", "d6,d1");  // d5 = dividend's outgoing bit
    emit("move.l", "d2,a0");  // a0 = remainder before shifting
    emit("lsl.l", "d6,d2");
    emit("or.l", "d5,d2");
    emit("lsl.l", "d6,d3");
    emit("move.l", "a0,d5");
    emit("lsr.l", "d7,d5");
    emit("tst.l", "d5");
    emit("bne", Lsub);
    emit("cmp.l", "d0,d2");
    emit("bcc", Lsub);
    emit("bra", Lnext);
    emitLabel(Lsub);
    emit("sub.l", "d0,d2");
    emit("or.l", "d6,d3");
    emitLabel(Lnext);
    emit("bra", Lloop);
    emitLabel(Ldone);
    if (!isUnsigned) {
        std::string LskipQ = newLabel(), LskipR = newLabel();
        emit("move.l", "sp,a0");
        emit("move.l", "0(a0),d5");
        emit("move.l", "4(a0),d4");
        emit("eor.l", "d4,d5");
        emit("tst.l", "d5");
        emit("beq", LskipQ);
        emit("not.l", "d3");
        emit("add.l", "#1,d3");
        emitLabel(LskipQ);
        emit("tst.l", "d4");
        emit("beq", LskipR);
        emit("not.l", "d2");
        emit("add.l", "#1,d2");
        emitLabel(LskipR);
        emit("addq.l", "#8,sp");
    }
    emit("move.l", "(sp)+,a0");
}

void M68kCodegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    bool isUnsigned = lhs.type.isUnsigned;
    if (isWide(lhs.type)) {
        genWideCompare(op, lhs, rhs, isUnsigned);
        return;
    }
    if (op == "==") return emitCompare(lhs, rhs, "beq");
    if (op == "!=") return emitCompare(lhs, rhs, "bne");
    if (op == "<") return emitCompare(lhs, rhs, isUnsigned ? "bcs" : "blt");
    if (op == "<=") return emitCompare(lhs, rhs, isUnsigned ? "bls" : "ble");
    if (op == ">") return emitCompare(lhs, rhs, isUnsigned ? "bhi" : "bgt");
    if (op == ">=") return emitCompare(lhs, rhs, isUnsigned ? "bcc" : "bge");
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// CMP.L <ea>,Dn sets condition codes for Dn-ea; branchIfTrue (BHI/BLS/BCC/BCS
// unsigned, BGT/BLE/BGE/BLT signed) is applied directly, no fixup needed.
void M68kCodegen::emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &branchIfTrue) {
    genExpr(lhs);
    emit("move.l", "d0,-(sp)");
    genExpr(rhs);
    emit("move.l", "(sp)+,d1");  // d1 = lhs, d0 = rhs
    emit("cmp.l", "d0,d1");  // flags = d1 - d0 = lhs - rhs
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit(branchIfTrue, Ltrue);
    emit("moveq", "#0,d0");
    emit("bra", Ldone);
    emitLabel(Ltrue);
    emit("moveq", "#1,d0");
    emitLabel(Ldone);
}

// A wide operand's truthiness needs both words: `orl d1,d0` folds them before
// cmpl, discarding the combined value safely.
void M68kCodegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("or.l", "d1,d0");
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    emit("tst.l", "d0");
    emit("beq", Lfalse);
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or.l", "d1,d0");
    emit("tst.l", "d0");
    emit("beq", Lfalse);
    emit("bra", Ltrue);
    emitLabel(Lfalse);
    emit("moveq", "#0,d0");
    emit("bra", Ldone);
    emitLabel(Ltrue);
    emit("moveq", "#1,d0");
    emitLabel(Ldone);
}

void M68kCodegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("or.l", "d1,d0");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    emit("tst.l", "d0");
    emit("bne", Ltrue);
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or.l", "d1,d0");
    emit("tst.l", "d0");
    emit("bne", Ltrue);
    emit("bra", Lfalse);
    emitLabel(Ltrue);
    emit("moveq", "#1,d0");
    emit("bra", Ldone);
    emitLabel(Lfalse);
    emit("moveq", "#0,d0");
    emitLabel(Ldone);
}

void M68kCodegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or.l", "d1,d0");
    emit("tst.l", "d0");
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit("beq", Ltrue);
    emit("moveq", "#0,d0");
    emit("bra", Ldone);
    emitLabel(Ltrue);
    emit("moveq", "#1,d0");
    emitLabel(Ldone);
}

std::optional<std::string> M68kCodegen::assembleInProcess(const std::string &asmText,
                                                            const std::string &format) const {
    if (format == "raw") return assembleM68k(asmText, cpu_);
    // Other formats: build one format-neutral ObjectFile, then serialize it with
    // that format's FileFormatWriter.
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleM68kObject(asmText, cpu_);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> M68kCodegen::debugMap(const std::string &asmText, const std::string &format,
        const std::string &sourcePath) const {
    (void)format;
    return assembleM68kDebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/false, cpu_);
}

std::optional<std::string> M68kCodegen::debugMapPreLink(const std::string &asmText,
                                                    const std::string &sourcePath) const {
    return assembleM68kDebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true, cpu_);
}

// Only emits a marker when `debugMapEnabled_` (set via setDebugMapEnabled(),
// before generate() runs) and `line` actually differs from the last one
// emitted - see Pdp7Codegen.cpp's identical emitSourceLine(), which this
// mirrors exactly.
void M68kCodegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
