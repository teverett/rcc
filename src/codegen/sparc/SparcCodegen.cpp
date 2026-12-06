#include "SparcCodegen.h"

#include <cstdint>
#include <tuple>
#include <stdexcept>

#include "SparcAssembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Where the whole program is loaded and starts executing; the simulator sets the CPU's
// PC here directly. Must match SparcAssembler.h's kSparcBaseAddress.
constexpr uint32_t kBaseAddress = 0x00004000u;

// Where the entry sequence points `sp` before calling main() - above the loaded program
// and its data, growing down into unused RAM.
constexpr uint32_t kInitialSP = 0x00100000u;
}  // namespace

// A Local's or Param's effective address, relative to `fp` - see genFunction() for the
// frame layout. Never called for a Global, which uses a fixed label instead.
void SparcCodegen::loadSlotAddr(const std::string &reg, const ir::Slot *slot) {
    int off = slotFrameByteOffset(slot);
    if (off == 0) {
        movReg(reg, "fp");
        return;
    }
    emit("add", cat("fp,", off, ",", reg));
}

void SparcCodegen::loadImmediate(const std::string &reg, int32_t v) {
    if (v >= -4096 && v <= 4095) {
        emit("or", cat("g0,", v, ",", reg));
        return;
    }
    uint32_t uv = static_cast<uint32_t>(v);
    uint32_t hi = (uv >> 10) & 0x3FFFFFu;
    uint32_t lo = uv & 0x3FFu;
    emit("sethi", cat(hi, ",", reg));
    emit("or", cat(reg, ",", lo, ",", reg));
}

// A literal element's decimal text; a symbol element is the referenced Slot's or
// Function's label, written out bare - `dw` evaluates and relocates it as kSparcRelocAbs32.
std::string SparcCodegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(static_cast<int32_t>(static_cast<uint32_t>(e.value)));
    return e.slot ? label(e.slot) : label(e.func);
}

// Only called for a Global array - its storage is one fixed trailer blob, resolved once
// by the assembler/linker. A Local array gets a fresh frame slot per call instead, so its
// initializer is stored at runtime (see genLocalArrayInit()). `elemType`'s width picks
// `db`/`dh`/`dw` (a `long long` element, `w==8`, splits into two `dw`s: low word, high).
void SparcCodegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values,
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
    trailer_.push_back(line.str());
}

// Stores a Local array's initializer into its freshly reserved frame slots, one element
// per call. Element i's address is the array's base, its lowest address, plus `w*i`,
// matching genIndexAddr()'s base-plus-scaled-index addressing.
void SparcCodegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        int disp = slotFrameByteOffset(slot) + w * static_cast<int>(i);
        if (w == 8 && !elem.isSymbol) {
            auto v = static_cast<uint64_t>(elem.value);
            loadImmediate("t0", static_cast<int32_t>(static_cast<uint32_t>(v)));
            emit("stind", cat("fp,t0,", disp));
            loadImmediate("t0", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
            emit("stind", cat("fp,t0,", (disp + 4)));
            continue;
        }
        if (elem.isSymbol) {
            loadAddress("t0", elem.slot ? label(elem.slot) : label(elem.func));
        } else {
            loadImmediate("t0", static_cast<int32_t>(static_cast<uint32_t>(elem.value)));
        }
        if (w == 1) {
            emit("stindb", cat("fp,t0,", disp));
        } else if (w == 2) {
            emit("stindh", cat("fp,t0,", disp));
        } else {
            emit("stind", cat("fp,t0,", disp));
        }
    }
}

void SparcCodegen::loadAddress(const std::string &reg, const std::string &lbl) {
    emit("sethi", cat("%hi(", lbl, "),", reg));
    emit("or", cat(reg, ",%lo(", lbl, "),", reg));
}

void SparcCodegen::movReg(const std::string &dst, const std::string &src) {
    emit("or", cat("g0,", src, ",", dst));
}

void SparcCodegen::emitTransfer(const std::string &mnemonic, const std::string &operands) {
    if (operands.empty()) {
        emit(mnemonic);
    } else {
        emit(mnemonic, operands);
    }
    emit("nop");
}

// WRY is a delayed write: the manual (Appendix B, "Write State Register Instructions") leaves
// the Y value read by any of the next three instructions undefined, so three `nop`s separate
// it from the `sdiv`/`udiv` that reads it.
void SparcCodegen::emitWriteY(const std::string &src) {
    emit("wr", cat(src, ",g0,%y"));
    emit("nop");
    emit("nop");
    emit("nop");
}

// Loads/stores `slot`'s scalar value - a Global goes through its fixed label address
// plus loadOperand()/storeOperand(); a Local or Param goes directly through
// loadOperandDisp()/storeOperandDisp() at `slotFrameByteOffset()`.
void SparcCodegen::loadSlotValue(const ir::Slot *slot) {
    if (slot->kind == ir::SlotKind::Global) {
        loadAddress("t2", label(slot));
        loadOperand("t2", slot->type);
        return;
    }
    loadOperandDisp(slotFrameByteOffset(slot), slot->type);
}

void SparcCodegen::storeSlotValue(const ir::Slot *slot) {
    if (slot->kind == ir::SlotKind::Global) {
        loadAddress("t2", label(slot));
        storeOperand("t2", slot->type);
        return;
    }
    storeOperandDisp(slotFrameByteOffset(slot), slot->type);
}

std::string SparcCodegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    // Real separate compilation means `prog` may not define `main` at all. In
    // `objectMode`, no object file emits this entry sequence itself - the linker
    // synthesizes exactly one once every object is merged and `main`'s address is
    // resolvable. An object file's base is `org 0`; placing it is the linker's job.
    { emitRaw(cat("org ", (objectMode ? 0 : kBaseAddress))); emitRaw(""); }
    if (!objectMode) {
        emitLabel("_start");
        uint32_t hi = (kInitialSP >> 10) & 0x3FFFFFu;
        uint32_t lo = kInitialSP & 0x3FFu;
        emit("sethi", cat(hi, ",sp"));
        emit("or", cat("sp,", lo, ",sp"));
        emitTransfer("call", label(mainFn));
        // The result sits in t0 the moment execution reaches `halt`.
        { emitLabel("halt"); emitTransfer("ba", "halt"); emitRaw(""); }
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
        // An external global isn't defined in this file - it must never get a storage
        // word here, only be referenced by name, letting the assembler defer it to a
        // relocation.
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t gTrailerStart = trailer_.size();
        const std::string lbl = label(slot.get());
        // SPARC traps a misaligned halfword/word access, so every global starts on its own
        // natural boundary (a struct's or a long long's on a word one).
        int elemW = isAggregateValue(slot->type) ? 4 : widthOfType(slot->type);
        trailer_.push_back(cat("align ", elemW >= 4 ? 4 : elemW));
        if (isAggregateValue(slot->type)) {
            // No struct/union initializer exists in this subset, so this
            // (whether a single aggregate or an array of them - checked
            // ahead of the plain-array branch below, since arraySize > 0
            // means an element count here, not a scalar array of
            // slot->type) is always zero-filled; reuses declareArray's own
            // element-list emission rather than a new directive, since
            // this assembler dialect has no "reserve N zero bytes" form of
            // its own.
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
        trailerRanges.push_back({slot->sourceFile, gTrailerStart, trailer_.size()});
    }

    // The linker places objects back to back, so each one ends word-aligned to keep the next
    // object's instructions on a 4-byte boundary.
    trailer_.push_back("align 4");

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

std::map<std::string, std::string> SparcCodegen::perFileAsm() const { return perFileAsm_; }

// Every function gives its own call activation a per-call frame on the hardware stack,
// addressed through `fp`. The prologue:
//
//   sub sp,4,sp ; stind sp,lr  - push the return address left in `lr`, freeing it for
//                                this function's own calls
//   sub sp,4,sp ; stind sp,fp  - push the caller's `fp`
//   or g0,sp,fp                - fp now addresses this call's saved-fp word
//   sub sp,4*frameSize,sp      - reserve this call's Locals (only when frameSize > 0)
//
// leaves this layout relative to `fp`: `[fp+0]` the caller's `fp`, `[fp+4]` the return
// address, `[fp+8+4*i]` the caller's i'th pushed argument - loadSlotAddr()/
// loadOperandDisp()/storeOperandDisp() compute both the Param and Local case from this
// `fp`. Every word below the reserved Locals is free for temp spills, always balanced so
// `sp` is back at `fp-frameSize` by the time emitEpilogue() runs.
//
// Because every call gets its own pushed frame, direct and mutual recursion each get
// independent storage per call, limited only by the hardware stack (kInitialSP).
void SparcCodegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    { emit("sub", "sp,4,sp"); emit("stind", "sp,lr"); }
    { emit("sub", "sp,4,sp"); emit("stind", "sp,fp"); }
    emit("or", "g0,sp,fp");
    if (fn.func->frameSize > 0) emit("sub", cat("sp,", fn.func->frameSize, ",sp"));
    genStmt(*fn.body);
    emitEpilogue();
    { emitTransfer("retl"); emitRaw(""); }
}

// Undoes genFunction()'s prologue, right before a `retl`. `fp` must still hold this
// call's frame address when `[fp+0]`/`[fp+4]` are read and the new `sp` computed, before
// `fp` itself is overwritten. Never touches `t0`/`t1`, which already hold the return
// value by now.
void SparcCodegen::emitEpilogue() {
    { emit("add", "fp,4,t2"); emit("ldind", "t2,t3"); }  // t3 = saved lr, at [fp+4]
    emit("ldind", "fp,t2");                   // t2 = saved fp, at [fp+0]
    emit("add", "fp,8,sp");                   // sp = fp+8 - the caller's own post-push sp
    emit("or", "g0,t3,lr");
    emit("or", "g0,t2,fp");
}

void SparcCodegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            if (isWide(s.cond->type)) emit("or", "t0,t1,t0");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("cmp", "t0,0");
            emitTransfer("beq", (s.elseStmt ? Lelse : Ldone));
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emitTransfer("ba", Ldone);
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
            if (isWide(s.cond->type)) emit("or", "t0,t1,t0");
            emit("cmp", "t0,0");
            emitTransfer("beq", Lend);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emitTransfer("ba", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emitTransfer("ba", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emitTransfer("ba", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            // An early exit bypasses genFunction()'s fall-through epilogue, so the same
            // frame teardown is inlined here too.
            emitEpilogue();
            emitTransfer("retl");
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
            // `__asmline` lets SparcAssembler.cpp report an error inside the block against its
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
            emitTransfer("ba", irLabel(s.labelId));
            return;
        }
    }
}

void SparcCodegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                auto v = static_cast<uint64_t>(e.intValue);
                loadImmediate("t0", static_cast<int32_t>(static_cast<uint32_t>(v)));
                loadImmediate("t1", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
                return;
            }
            loadImmediate("t0", static_cast<int32_t>(static_cast<uint32_t>(e.intValue)));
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
                genIndexAddr(e.slot, *e.lhs);  // t2 = target address
                { emit("sub", "sp,4,sp"); emit("stind", "sp,t2"); }
                genExpr(*e.rhs);
                { emit("ldind", "sp,t2"); emit("add", "sp,4,sp"); }
                storeOperand("t2", e.slot->type);
                return;
            }
            genExpr(*e.rhs);
            storeSlotValue(e.slot);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            // Stores at e.type's width/signedness - the pointee type of a typed pointer,
            // or a plain int word for untyped-int-as-address. storeOperand() handles a
            // wide (8-byte) pointee too, storing t0/t1 at addrReg/addrReg+4.
            genExpr(*e.lhs);  // t0 = pointer value
            { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
            genExpr(*e.rhs);  // t0, or t1:t0 if wide
            { emit("ldind", "sp,t2"); emit("add", "sp,4,sp"); }
            storeOperand("t2", e.type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);  // t2 = address
                genCompoundThroughT2(e);
                return;
            }
            // Plain scalar target - loadSlotValue()/storeSlotValue() address it afresh
            // with no side effect, so there's no address to hold across `e.rhs`'s
            // evaluation.
            genExpr(*e.rhs);  // t0 = rhs
            movReg("t1", "t0");  // t1 = rhs
            loadSlotValue(e.slot);  // t0 = old
            if (e.yieldOld) { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowT0To(e.type);
            storeSlotValue(e.slot);
            if (e.yieldOld) { emit("ldind", "sp,t0"); emit("add", "sp,4,sp"); }
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);  // t0 = pointer value
            movReg("t2", "t0");  // t2 = address
            genCompoundThroughT2(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            if (isWide(e.lhs->type)) emit("or", "t0,t1,t0");
            emit("cmp", "t0,0");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emitTransfer("beq", Lelse);
            genExpr(*e.rhs);
            emitTransfer("ba", Ldone);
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
                    emit("sub", "g0,t0,t0");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                // Loads at e.type's width/signedness - see DerefAssign above.
                genExpr(*e.rhs);  // t0 = pointer value
                movReg("t2", "t0");
                loadOperand("t2", e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("xor", "t0,-1,t0");
                if (isWide(e.rhs->type)) emit("xor", "t1,-1,t1");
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
            // Pushed right-to-left, so argument 0 ends up closest to the stack top when
            // `call` runs. Once the callee's prologue has pushed `lr` and `fp`, argument
            // 0 sits at `fp+8`, argument i at `fp+8+4*i`. The caller cleans the arguments
            // off afterwards (`call` never touches `sp`). A wide (`long long`) argument
            // takes two words, its low word at the lower address, matching a wide Param's
            // frameOffset/frameOffset+4 layout.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    { emit("sub", "sp,8,sp"); emit("stind", "sp,t0"); emit("stind", "sp,t1,4"); }
                    totalBytes += 8;
                } else {
                    { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
                    totalBytes += 4;
                }
            }
            emitTransfer("call", label(e.func));
            if (totalBytes > 0) emit("add", cat("sp,", totalBytes, ",sp"));
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same stack-based argument convention as the Call case above (no register
            // windows involved - this backend's own ABI passes every argument on the stack,
            // same as a RISC design with no hardware call-stack support would) - the
            // callee's own entry address is evaluated LAST, after every argument is already
            // pushed, since genExpr() uses t0/t1 as its own working registers and would
            // otherwise clobber it before the call. "jmpl t0,lr" transfers control to
            // whatever address t0 holds and leaves the address of this instruction in lr,
            // the same return-address convention a direct `call` leaves, so the callee's
            // `retl` epilogue returns correctly regardless of how it was called.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("sub", "sp,8,sp");
                    emit("stind", "sp,t0");
                    emit("stind", "sp,t1,4");
                    totalBytes += 8;
                } else {
                    emit("sub", "sp,4,sp");
                    emit("stind", "sp,t0");
                    totalBytes += 4;
                }
            }
            genExpr(*e.lhs);  // t0 = the callee's own entry address
            emitTransfer("jmpl", "t0,lr");
            if (totalBytes > 0) emit("add", cat("sp,", totalBytes, ",sp"));
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            // No trap table is set up on this bare-metal target, so interrupt
            // enable/disable is a no-op.
            (void)e;
            return;
        }
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

// `t2` holds the computed address. `arraySize > 0` means the base is a compile-time-known
// address (a Global's label, or a Local's `fp`-relative address - the array's first
// byte); otherwise `slot` is a plain pointer variable, so the base comes from reading
// that variable's own stored value first.
//
// The index is scaled by the element width: a shift for 1/2/4/8 bytes, an `smul` for any
// other width (a struct's). A Global or Local array's elements sit at increasing addresses as the index grows
// (`base+i*w`), a Local array's base being its lowest address, element 0.
void SparcCodegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);  // t0 = index
    int shift = elemShift(slot->type);
    if (shift > 0) {
        emit("sll", cat("t0,", shift, ",t0"));
    } else if (shift < 0) {
        loadImmediate("t1", widthOfType(slot->type));
        emit("smul", "t0,t1,t0");
    }
    bool isGlobal = slot->kind == ir::SlotKind::Global;
    if (slot->arraySize > 0) {
        if (isGlobal) {
            loadAddress("t2", label(slot));
        } else {
            loadSlotAddr("t2", slot);
        }
        emit("add", "t2,t0,t2");
    } else {
        if (isGlobal) {
            loadAddress("t1", label(slot));
            emit("ldind", "t1,t1");  // t1 = the pointer variable's own stored value
        } else {
            emit("ldind", cat("fp,t1,", slotFrameByteOffset(slot)));  // t1 = the pointer variable's value
        }
        emit("add", "t1,t0,t2");
    }
}

void SparcCodegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadOperand("t2", e.slot->type);
}

void SparcCodegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") { emit("add", "t0,t1,t0"); return; }
    if (op == "-") { emit("sub", "t0,t1,t0"); return; }
    if (op == "*") { emit("smul", "t0,t1,t0"); return; }
    if (op == "&") { emit("and", "t0,t1,t0"); return; }
    if (op == "|") { emit("or", "t0,t1,t0"); return; }
    if (op == "^") { emit("xor", "t0,t1,t0"); return; }
    if (op == "<<" || op == ">>") {
        const char *insn = op == "<<" ? "sll" : (isUnsigned ? "srl" : "sra");
        emit(insn, "t0,t1,t0");
        return;
    }
    // "/" or "%" - t5 is free scratch here, used to swap old/rhs into t1/t0 so the same
    // divide sequence as genDivMod() applies unchanged. Clobbers t2; callers that still
    // need t2 afterward must preserve it around this call.
    movReg("t5", "t0");  // t5 = old
    movReg("t0", "t1");  // t0 = rhs (divisor)
    movReg("t1", "t5");  // t1 = old (dividend)
    // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
    // *narrower* unsigned type promotes to plain signed `int` first, same as a signed one, so
    // the plain `isUnsigned` above (correct for `<<`/`>>`, which really does want the storage
    // type's own signedness) would wrongly force this unsigned too. See IRBuilder.cpp's own
    // buildCompoundRhs() for the matching half of this fix.
    isUnsigned = (type.isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned;
    if (isUnsigned) {
        emitWriteY("g0");
    } else {
        { emit("sra", "t1,31,t2"); emitWriteY("t2"); }
    }
    const char *divInsn = isUnsigned ? "udiv" : "sdiv";
    const char *mulInsn = isUnsigned ? "umul" : "smul";
    if (op == "%") {
        emit(divInsn, "t1,t0,t2");  // t2 = quotient (old/rhs)
        emit(mulInsn, "t2,t0,t2");   // t2 = quotient * rhs
        emit("sub", "t1,t2,t0");                  // t0 = old - quotient*rhs = remainder
    } else {
        emit(divInsn, "t1,t0,t0");
    }
}

// t2 must already hold the resolved address on entry, with nothing else live; it is
// stashed on the stack across `e.rhs`'s evaluation and again around genCompoundOp(),
// since either can clobber it.
void SparcCodegen::genCompoundThroughT2(const ir::Expr &e) {
    { emit("sub", "sp,4,sp"); emit("stind", "sp,t2"); }
    genExpr(*e.rhs);                 // t0 = rhs
    movReg("t1", "t0");                // t1 = rhs, held across the t2 reload below
    { emit("ldind", "sp,t2"); emit("add", "sp,4,sp"); }  // t2 = address
    loadOperand("t2", e.type);            // t0 = old
    if (e.yieldOld) { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
    { emit("sub", "sp,4,sp"); emit("stind", "sp,t2"); }    // re-stash the address around genCompoundOp()
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));              // t0 = new (raw)
    narrowT0To(e.type);
    { emit("ldind", "sp,t2"); emit("add", "sp,4,sp"); }       // t2 = address restored
    if (e.yieldOld) {
        movReg("t3", "t0");                       // t3 = new
        { emit("ldind", "sp,t0"); emit("add", "sp,4,sp"); }  // t0 = old
        movReg("t4", "t0");                           // t4 = old, preserved across the store below
        movReg("t0", "t3");                            // t0 = new (storeOperand always stores from t0)
        storeOperand("t2", e.type);                       // t2 still addresses the target
        movReg("t0", "t4");                                // t0 = old (final result)
    } else {
        storeOperand("t2", e.type);  // t0 already = new; t2 still addresses the target
    }
}

void SparcCodegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        if (operand.slot->kind == ir::SlotKind::Global) {
            loadAddress("t2", label(operand.slot));
        } else {
            loadSlotAddr("t2", operand.slot);
        }
        movReg("t0", "t2");
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        movReg("t0", "t2");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        loadAddress("t2", label(operand.func));
        movReg("t0", "t2");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

// Loads a value of `type` from the address already in `addrReg` into `t0` (or `t1:t0`
// for a `long long`), using this dialect's sign-/zero-extending byte/halfword load
// mnemonics for a narrower-than-int source.
void SparcCodegen::loadOperand(const std::string &addrReg, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit((type.isUnsigned ? "ldindb" : "ldindsb"), cat(addrReg, ",t0"));
    } else if (w == 2) {
        emit((type.isUnsigned ? "ldindh" : "ldindsh"), cat(addrReg, ",t0"));
    } else if (w == 4) {
        emit("ldind", cat(addrReg, ",t0"));
    } else {  // 8 - long long: t1:t0 (hi:lo), low word first
        emit("ldind", cat(addrReg, ",t0"));
        emit("ldind", cat(addrReg, ",t1,4"));
    }
}

void SparcCodegen::storeOperand(const std::string &addrReg, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("stindb", cat(addrReg, ",t0"));
    } else if (w == 2) {
        emit("stindh", cat(addrReg, ",t0"));
    } else if (w == 4) {
        emit("stind", cat(addrReg, ",t0"));
    } else {
        emit("stind", cat(addrReg, ",t0"));
        emit("stind", cat(addrReg, ",t1,4"));
    }
}

// The same loads/stores as loadOperand()/storeOperand(), but directly at `fp+disp`
// (no separate address computation) - the Local/Param fast path, folding `disp` into
// the load/store instruction's own displacement field.
void SparcCodegen::loadOperandDisp(int disp, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit((type.isUnsigned ? "ldindb" : "ldindsb"), cat("fp,t0,", disp));
    } else if (w == 2) {
        emit((type.isUnsigned ? "ldindh" : "ldindsh"), cat("fp,t0,", disp));
    } else if (w == 4) {
        emit("ldind", cat("fp,t0,", disp));
    } else {
        emit("ldind", cat("fp,t0,", disp));
        emit("ldind", cat("fp,t1,", (disp + 4)));
    }
}

void SparcCodegen::storeOperandDisp(int disp, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("stindb", cat("fp,t0,", disp));
    } else if (w == 2) {
        emit("stindh", cat("fp,t0,", disp));
    } else if (w == 4) {
        emit("stind", cat("fp,t0,", disp));
    } else {
        emit("stind", cat("fp,t0,", disp));
        emit("stind", cat("fp,t1,", (disp + 4)));
    }
}

void SparcCodegen::narrowT0To(Type to) {
    int w = widthOfType(to);
    if (w == 1) {
        emit("sll", "t0,24,t0");
        emit((to.isUnsigned ? "srl" : "sra"), "t0,24,t0");
    } else if (w == 2) {
        emit("sll", "t0,16,t0");
        emit((to.isUnsigned ? "srl" : "sra"), "t0,16,t0");
    }
    // 4 bytes (Int/Long): t0 already holds the full value. 8 never reaches here.
}

// An implicit or explicit type conversion. Every arithmetic/comparison operand narrower
// than `int` is already promoted by IRBuilder, so the only work here is crossing the
// int/`long long` boundary (sign/zero-extending t0 into t1, or dropping t1), or
// re-truncating+re-extending t0 for a narrower target.
void SparcCodegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    genExpr(*e.lhs);  // t0, or t1:t0 if fromWide
    if (fromWide && !toWide) {
        narrowT0To(to);  // t1 is simply discarded
    } else if (!fromWide && toWide) {
        if (from.isUnsigned) {
            emit("or", "g0,0,t1");
        } else {
            emit("sra", "t0,31,t1");  // sign-extend t0 into t1
        }
    } else if (!fromWide && !toWide) {
        narrowT0To(to);
    }
    // fromWide && toWide: the bit pattern is already correct.
}

// `long long` add/sub (lhs OP rhs): `addcc`/`subcc` on the low words sets the carry/borrow
// that `addx`/`subx` folds into the high words.
void SparcCodegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd) {
    genExpr(lhs);  // t1:t0 = lhs
    { emit("sub", "sp,8,sp"); emit("stind", "sp,t0"); emit("stind", "sp,t1,4"); }
    genExpr(rhs);  // t1:t0 = rhs
    { emit("or", "g0,t0,t3"); emit("or", "g0,t1,t4"); }  // t3:t4 = rhs (lo:hi)
    { emit("ldind", "sp,t0"); emit("ldind", "sp,t1,4"); emit("add", "sp,8,sp"); }  // t1:t0 = lhs
    if (isAdd) {
        emit("addcc", "t0,t3,t0");
        emit("addx", "t1,t4,t1");
    } else {
        emit("subcc", "t0,t3,t0");
        emit("subx", "t1,t4,t1");
    }
}

// `long long` multiply, keeping the low 64 bits of the true 128-bit product - the standard
// 32-on-32 cross-multiply decomposition. The low words multiply with `umul`, whose Y result is
// the unsigned high half that carries into the result's high word; each cross term only
// contributes its low 32 bits, which don't depend on signedness.
void SparcCodegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);  // t1:t0 = lhs
    { emit("sub", "sp,8,sp"); emit("stind", "sp,t0"); emit("stind", "sp,t1,4"); }
    genExpr(rhs);  // t1:t0 = rhs
    { emit("or", "g0,t0,t5"); emit("or", "g0,t1,t6"); }  // t5:t6 = rhs (lo:hi)
    { emit("ldind", "sp,t3"); emit("ldind", "sp,t4,4"); emit("add", "sp,8,sp"); }  // t3:t4 = lhs (lo:hi)
    emit("smul", "t3,t6,t6");  // t6 = lhs_lo*rhs_hi (low word)
    emit("smul", "t4,t5,t4");  // t4 = lhs_hi*rhs_lo (low word)
    { emit("umul", "t3,t5,t0"); emit("rd", "%y,t1"); }  // t1:t0 = lhs_lo*rhs_lo, unsigned
    { emit("add", "t1,t6,t1"); emit("add", "t1,t4,t1"); }
}

void SparcCodegen::genNegate64() {
    emit("subcc", "g0,t0,t0");
    emit("subx", "g0,t1,t1");
}

// Classic bit-serial shift/compare/subtract long division, using the stack for scratch
// and displacement-operand `ldind`/`stind` throughout. `isUnsigned` false divides
// magnitudes: lhs/rhs sign bits are read out of the pushed operand words, each negated
// in place if set, then restored on the result per C's truncating-division rule.
void SparcCodegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    { emit("sub", "sp,8,sp"); emit("stind", "sp,t1"); emit("stind", "sp,t0,4"); }  // [sp]=lhs_hi,[sp+4]=lhs_lo
    genExpr(rhs);
    { emit("sub", "sp,8,sp"); emit("stind", "sp,t1"); emit("stind", "sp,t0,4"); }  // [sp]=rhs_hi,[sp+4]=rhs_lo
    emit("sub", "sp,36,sp");
    // Scratch layout at sp+0: n_lo,n_hi,d_lo,d_hi,r_lo,r_hi,q_lo,q_hi,cnt (9 words, 36 bytes)
    // The stashed operands sit above it: [sp+36]=rhs_hi, [sp+40]=rhs_lo, [sp+44]=lhs_hi,
    // [sp+48]=lhs_lo.
    { emit("ldind", "sp,t0,48"); emit("stind", "sp,t0,0"); }   // n_lo = lhs_lo
    { emit("ldind", "sp,t0,44"); emit("stind", "sp,t0,4"); }   // n_hi = lhs_hi
    { emit("ldind", "sp,t0,40"); emit("stind", "sp,t0,8"); }   // d_lo = rhs_lo
    { emit("ldind", "sp,t0,36"); emit("stind", "sp,t0,12"); }  // d_hi = rhs_hi
    { emit("stind", "sp,g0,16"); emit("stind", "sp,g0,20"); }  // r = 0
    { emit("stind", "sp,g0,24"); emit("stind", "sp,g0,28"); }  // q = 0
    { emit("or", "g0,64,t0"); emit("stind", "sp,t0,32"); }     // cnt = 64, one iteration per dividend bit

    if (!isUnsigned) {
        { emit("ldind", "sp,t0,4"); emit("srl", "t0,31,t0"); emit("stind", "sp,t0,40"); }    // [sp+40] = lhsSign
        { emit("ldind", "sp,t0,12"); emit("srl", "t0,31,t0"); emit("stind", "sp,t0,44"); }   // [sp+44] = rhsSign
        std::string LskipNegN = newLabel(), LskipNegD = newLabel();
        { emit("ldind", "sp,t0,40"); emit("cmp", "t0,0"); emitTransfer("beq", LskipNegN); }
        { emit("ldind", "sp,t0,0"); emit("ldind", "sp,t1,4"); }
        genNegate64();
        { emit("stind", "sp,t0,0"); emit("stind", "sp,t1,4"); }
        emitLabel(LskipNegN);
        { emit("ldind", "sp,t0,44"); emit("cmp", "t0,0"); emitTransfer("beq", LskipNegD); }
        { emit("ldind", "sp,t0,8"); emit("ldind", "sp,t1,12"); }
        genNegate64();
        { emit("stind", "sp,t0,8"); emit("stind", "sp,t1,12"); }
        emitLabel(LskipNegD);
    }

    std::string Lloop = newLabel(), Ldone = newLabel();
    std::string LhiDiff = newLabel(), LsubYes = newLabel(), LsubNo = newLabel(), LshiftQ = newLabel();
    emitLabel(Lloop);
    { emit("ldind", "sp,t0,32"); emit("cmp", "t0,0"); emitTransfer("beq", Ldone); }
    { emit("sub", "t0,1,t0"); emit("stind", "sp,t0,32"); }

    // n <<= 1 (0-filled), capturing its own old top bit into t3.
    { emit("ldind", "sp,t0,4"); emit("srl", "t0,31,t0"); emit("or", "g0,t0,t3"); }
    { emit("ldind", "sp,t0,0"); emit("srl", "t0,31,t0"); emit("or", "g0,t0,t4"); }
    { emit("ldind", "sp,t0,0"); emit("sll", "t0,1,t0"); emit("stind", "sp,t0,0"); }
    { emit("ldind", "sp,t0,4"); emit("sll", "t0,1,t0"); emit("or", "t0,t4,t0"); emit("stind", "sp,t0,4"); }

    // r = (r << 1) | (n's old top bit, in t3).
    { emit("ldind", "sp,t0,16"); emit("srl", "t0,31,t0"); emit("or", "g0,t0,t5"); }
    { emit("ldind", "sp,t0,16"); emit("sll", "t0,1,t0"); emit("or", "t0,t3,t0"); emit("stind", "sp,t0,16"); }
    { emit("ldind", "sp,t0,20"); emit("sll", "t0,1,t0"); emit("or", "t0,t5,t0"); emit("stind", "sp,t0,20"); }

    // if (r >= d) { r -= d; quotient bit = 1 } else { quotient bit = 0 }
    { emit("ldind", "sp,t0,20"); emit("ldind", "sp,t1,12"); emit("cmp", "t0,t1"); emitTransfer("bne", LhiDiff); }
    { emit("ldind", "sp,t0,16"); emit("ldind", "sp,t1,8"); emit("cmp", "t0,t1"); emitTransfer("bltu", LsubNo); }
    emitTransfer("ba", LsubYes);
    emitLabel(LhiDiff);
    { emit("cmp", "t0,t1"); emitTransfer("bltu", LsubNo); }
    emitTransfer("ba", LsubYes);
    emitLabel(LsubYes);
    { emit("ldind", "sp,t0,16"); emit("ldind", "sp,t1,8"); emit("cmp", "t0,t1"); emitTransfer("bgeu", cat(LshiftQ, "_nb")); }
    { emit("or", "g0,1,t6"); emitTransfer("ba", cat(LshiftQ, "_bdone")); }
    { emitRaw(cat(LshiftQ, "_nb:")); emit("or", "g0,0,t6"); }
    emitRaw(cat(LshiftQ, "_bdone:"));
    { emit("sub", "t0,t1,t0"); emit("stind", "sp,t0,16"); }
    { emit("ldind", "sp,t0,20"); emit("ldind", "sp,t1,12"); emit("sub", "t0,t1,t0"); emit("sub", "t0,t6,t0"); emit("stind", "sp,t0,20"); }
    { emit("or", "g0,1,t3"); emitTransfer("ba", LshiftQ); }
    { emitLabel(LsubNo); emit("or", "g0,0,t3"); }
    emitLabel(LshiftQ);

    // q = (q << 1) | quotient bit (in t3).
    { emit("ldind", "sp,t0,24"); emit("srl", "t0,31,t0"); emit("or", "g0,t0,t5"); }
    { emit("ldind", "sp,t0,24"); emit("sll", "t0,1,t0"); emit("or", "t0,t3,t0"); emit("stind", "sp,t0,24"); }
    { emit("ldind", "sp,t0,28"); emit("sll", "t0,1,t0"); emit("or", "t0,t5,t0"); emit("stind", "sp,t0,28"); }
    emitTransfer("ba", Lloop);

    emitLabel(Ldone);
    if (!isUnsigned) {
        std::string LskipNegQ = newLabel(), LskipNegR = newLabel();
        { emit("ldind", "sp,t3,40"); emit("ldind", "sp,t0,44"); emit("xor", "t3,t0,t3"); }
        { emit("cmp", "t3,0"); emitTransfer("beq", LskipNegQ); }
        { emit("ldind", "sp,t0,24"); emit("ldind", "sp,t1,28"); }
        genNegate64();
        { emit("stind", "sp,t0,24"); emit("stind", "sp,t1,28"); }
        emitLabel(LskipNegQ);
        { emit("ldind", "sp,t3,40"); emit("cmp", "t3,0"); emitTransfer("beq", LskipNegR); }
        { emit("ldind", "sp,t0,16"); emit("ldind", "sp,t1,20"); }
        genNegate64();
        { emit("stind", "sp,t0,16"); emit("stind", "sp,t1,20"); }
        emitLabel(LskipNegR);
    }
    { emit("ldind", "sp,t0,24"); emit("ldind", "sp,t1,28"); }  // quotient
    { emit("ldind", "sp,t4,16"); emit("ldind", "sp,t5,20"); }  // remainder (saved past the scratch release)
    emit("add", "sp,52,sp");  // release the 9-word scratch + the 4 earlier stashed operand words
    if (wantRemainder) {
        { emit("or", "g0,t4,t0"); emit("or", "g0,t5,t1"); }
    }
}

// A `long long` shifted by a runtime count - a counted loop of 1-bit shifts, each
// carrying the bit that crosses the word boundary by hand.
void SparcCodegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    { emit("sub", "sp,8,sp"); emit("stind", "sp,t0"); emit("stind", "sp,t1,4"); }
    genExpr(rhs);  // t0 = shift count (already promoted to a plain int)
    emit("or", "g0,t0,t3");
    { emit("ldind", "sp,t0"); emit("ldind", "sp,t1,4"); emit("add", "sp,8,sp"); }  // t1:t0 restored = the value being shifted
    std::string Lloop = newLabel(), Ldone = newLabel();
    { emitLabel(Lloop); emit("cmp", "t3,0"); emitTransfer("beq", Ldone); emit("sub", "t3,1,t3"); }
    if (isLeft) {
        emit("srl", "t0,31,t4");       // t4 = t0's old top bit, carries into t1
        emit("sll", "t0,1,t0");
        { emit("sll", "t1,1,t1"); emit("or", "t1,t4,t1"); }
    } else {
        emit("sll", "t1,31,t4");       // t4 = (t1&1)<<31, carries into t0's top
        { emit("srl", "t0,1,t0"); emit("or", "t0,t4,t0"); }
        emit((isUnsigned ? "srl" : "sra"), "t1,1,t1");
    }
    emitTransfer("ba", Lloop);
    emitLabel(Ldone);
}

// A `long long` comparison - compare the high words first (signed or unsigned per
// `isUnsigned`), falling back to an unsigned compare of the low words only when the high
// words are equal.
void SparcCodegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs,
                                     bool isUnsigned) {
    genExpr(lhs);
    { emit("sub", "sp,8,sp"); emit("stind", "sp,t0"); emit("stind", "sp,t1,4"); }
    genExpr(rhs);
    { emit("or", "g0,t0,t5"); emit("or", "g0,t1,t6"); }  // t5:t6 = rhs (lo:hi)
    { emit("ldind", "sp,t3"); emit("ldind", "sp,t4,4"); emit("add", "sp,8,sp"); }  // t3:t4 = lhs (lo:hi)
    if (op == "==" || op == "!=") {
        std::string Lfalse = newLabel(), Ldone = newLabel();
        const char *onEqual = op == "==" ? "1" : "0";
        const char *onDiffer = op == "==" ? "0" : "1";
        { emit("cmp", "t3,t5"); emitTransfer("bne", Lfalse); }
        { emit("cmp", "t4,t6"); emitTransfer("bne", Lfalse); }
        { emit("or", cat("g0,", onEqual, ",t0")); emitTransfer("ba", Ldone); }
        { emitLabel(Lfalse); emit("or", cat("g0,", onDiffer, ",t0")); }
        emitLabel(Ldone);
        return;
    }
    // t0 = (hi differ) ? hiCompare(t4,t6) : loCompareUnsigned(t3,t5) - once the high
    // words are equal, the remaining 32 bits are a plain unsigned magnitude.
    std::string LhiDiff = newLabel(), Ldone = newLabel(), Lt = newLabel(), Lf = newLabel();
    { emit("cmp", "t4,t6"); emitTransfer("bne", LhiDiff); }
    std::string loBranch = op == "<" ? "bltu" : op == ">" ? "bgtu" : op == "<=" ? "bleu" : "bgeu";
    { emit("cmp", "t3,t5"); emitTransfer(loBranch, Lt); emitTransfer("ba", Lf); }
    { emitLabel(Lt); emit("or", "g0,1,t0"); emitTransfer("ba", Ldone); }
    { emitLabel(Lf); emit("or", "g0,0,t0"); emitTransfer("ba", Ldone); }
    emitLabel(LhiDiff);
    std::string hiBranch;
    if (isUnsigned) {
        hiBranch = loBranch;
    } else {
        hiBranch = op == "<" ? "blt" : op == ">" ? "bgt" : op == "<=" ? "ble" : "bge";
    }
    { emit("cmp", "t4,t6"); emitTransfer(hiBranch, Lt); emitTransfer("ba", Lf); }
    emitLabel(Ldone);
}

void SparcCodegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    // Every arithmetic/bitwise/comparison operand already shares one common type;
    // `e.lhs->type` names it, except for shift (only the LHS's type matters) and &&/||
    // (width-independent, handled by genLogicalAnd/Or below).
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAdd(*e.lhs, *e.rhs, op == "+");
            return;
        }
        genExpr(*e.lhs);
        { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
        genExpr(*e.rhs);
        { emit("ldind", "sp,t1"); emit("add", "sp,4,sp"); }  // t1 = lhs, t0 = rhs
        if (op == "+") {
            emit("add", "t1,t0,t0");  // t0 = lhs + rhs
        } else {
            emit("sub", "t1,t0,t0");  // t0 = lhs - rhs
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
            { emit("sub", "sp,8,sp"); emit("stind", "sp,t0"); emit("stind", "sp,t1,4"); }
            genExpr(*e.rhs);
            { emit("or", "g0,t0,t3"); emit("or", "g0,t1,t4"); }
            { emit("ldind", "sp,t0"); emit("ldind", "sp,t1,4"); emit("add", "sp,8,sp"); }
            { emit(insn, "t0,t3,t0"); emit(insn, "t1,t4,t1"); }
            return;
        }
        genExpr(*e.lhs);
        { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
        genExpr(*e.rhs);
        { emit("ldind", "sp,t1"); emit("add", "sp,4,sp"); }
        emit(insn, "t1,t0,t0");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
            return;
        }
        genExpr(*e.lhs);
        { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
        genExpr(*e.rhs);  // t0 = shift count
        movReg("t1", "t0");
        { emit("ldind", "sp,t0"); emit("add", "sp,4,sp"); }  // t0 = value to shift
        const char *insn = op == "<<" ? "sll" : (isUnsigned ? "srl" : "sra");
        emit(insn, "t0,t1,t0");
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

// Real hardware multiply (`smul`) - a full 32x32->32 product. Signedness doesn't matter
// for the low-order 32 bits `smul` keeps.
void SparcCodegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
    genExpr(rhs);
    { emit("ldind", "sp,t1"); emit("add", "sp,4,sp"); }  // t1 = lhs, t0 = rhs
    emit("smul", "t1,t0,t0");
}

// Real hardware divide (`sdiv`/`udiv`) gives only the quotient, treating the dividend as
// a 64-bit `Y:rs1` pair: `sra t1,31,t2` then `wr t2,g0,%y` seeds Y with the dividend's sign
// bits for the signed form (skipping this gives a wrong result for a negative dividend),
// or `wr g0,g0,%y` seeds an all-zero high half for unsigned. There is no remainder
// instruction, so `%` is synthesized as `sdiv`/`udiv` for the quotient, `smul`/`umul` to
// multiply back out, then `sub` to recover `dividend - quotient * divisor`.
void SparcCodegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
    genExpr(rhs);
    { emit("ldind", "sp,t1"); emit("add", "sp,4,sp"); }  // t1 = lhs (dividend), t0 = rhs (divisor)
    if (isUnsigned) {
        emitWriteY("g0");
    } else {
        { emit("sra", "t1,31,t2"); emitWriteY("t2"); }
    }
    const char *divInsn = isUnsigned ? "udiv" : "sdiv";
    const char *mulInsn = isUnsigned ? "umul" : "smul";
    if (!wantRemainder) {
        emit(divInsn, "t1,t0,t0");
        return;
    }
    emit(divInsn, "t1,t0,t2");   // t2 = quotient (t1/t0)
    emit(mulInsn, "t2,t0,t2");   // t2 = quotient * divisor
    emit("sub", "t1,t2,t0");    // t0 = t1 - t2 = dividend - quotient*divisor
}

// SPARC has no compare-and-set instruction - a comparison needs `cmp` (`subcc
// rs1,rs2,%g0`) plus a conditional branch to decide which boolean value to materialize.
// `isUnsigned` picks the plain or unsigned branch family for ordered comparisons;
// `==`/`!=` need no such choice.
void SparcCodegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    if (isWide(lhs.type)) {
        genWideCompare(op, lhs, rhs, lhs.type.isUnsigned);
        return;
    }
    bool isUnsigned = lhs.type.isUnsigned;
    genExpr(lhs);
    { emit("sub", "sp,4,sp"); emit("stind", "sp,t0"); }
    genExpr(rhs);
    { emit("ldind", "sp,t1"); emit("add", "sp,4,sp"); }  // t1 = lhs, t0 = rhs
    emit("cmp", "t1,t0");
    std::string branch;
    if (op == "<") branch = isUnsigned ? "bltu" : "blt";
    else if (op == ">") branch = isUnsigned ? "bgtu" : "bgt";
    else if (op == "<=") branch = isUnsigned ? "bleu" : "ble";
    else if (op == ">=") branch = isUnsigned ? "bgeu" : "bge";
    else if (op == "==") branch = "beq";
    else if (op == "!=") branch = "bne";
    else err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emitTransfer(branch, Ltrue);
    emit("or", "g0,0,t0");
    emitTransfer("ba", Ldone);
    { emitLabel(Ltrue); emit("or", "g0,1,t0"); }
    emitLabel(Ldone);
}

void SparcCodegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("or", "t0,t1,t0");
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    { emit("cmp", "t0,0"); emitTransfer("beq", Lfalse); }
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or", "t0,t1,t0");
    { emit("cmp", "t0,0"); emitTransfer("beq", Lfalse); }
    emitTransfer("ba", Ltrue);
    { emitLabel(Lfalse); emit("or", "g0,0,t0"); emitTransfer("ba", Ldone); }
    { emitLabel(Ltrue); emit("or", "g0,1,t0"); }
    emitLabel(Ldone);
}

void SparcCodegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("or", "t0,t1,t0");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    { emit("cmp", "t0,0"); emitTransfer("bne", Ltrue); }
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or", "t0,t1,t0");
    { emit("cmp", "t0,0"); emitTransfer("bne", Ltrue); }
    emitTransfer("ba", Lfalse);
    { emitLabel(Ltrue); emit("or", "g0,1,t0"); emitTransfer("ba", Ldone); }
    { emitLabel(Lfalse); emit("or", "g0,0,t0"); }
    emitLabel(Ldone);
}

void SparcCodegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    if (isWide(rhs.type)) emit("or", "t0,t1,t0");
    std::string Lfalse = newLabel(), Ldone = newLabel();
    { emit("cmp", "t0,0"); emitTransfer("bne", Lfalse); }
    { emit("or", "g0,1,t0"); emitTransfer("ba", Ldone); }
    { emitLabel(Lfalse); emit("or", "g0,0,t0"); }
    emitLabel(Ldone);
}

std::optional<std::string> SparcCodegen::assembleInProcess(const std::string &asmText,
                                                              const std::string &format) const {
    if (format == "raw") return assembleSparc(asmText);
    // `coff`/`elf`/`macho`/`aout`/`objraw`: builds one format-neutral ObjectFile, then
    // picks that format's FileFormatWriter to serialize it.
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleSparcObject(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> SparcCodegen::debugMap(const std::string &asmText, const std::string &format,
        const std::string &sourcePath) const {
    (void)format;
    return assembleSparcDebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> SparcCodegen::debugMapPreLink(const std::string &asmText,
                                                    const std::string &sourcePath) const {
    return assembleSparcDebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

// Only emits a marker when `debugMapEnabled_` (set via setDebugMapEnabled(),
// before generate() runs) and `line` actually differs from the last one
// emitted - see Pdp7Codegen.cpp's identical emitSourceLine(), which this
// mirrors exactly.
void SparcCodegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
