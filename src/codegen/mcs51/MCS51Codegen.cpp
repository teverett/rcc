#include "MCS51Codegen.h"

#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "MCS51Assembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

constexpr const char *kFrameStackLabel = kMCS51FrameStackLabel;
constexpr int kFrameStackBytes = kMCS51FrameStackBytes;
}  // namespace

void MCS51Codegen::allocXdata(const std::string &lbl, int count) {
    // `lbl` and the `xdata` statement must share one physical line
    // (the grammar only attaches a label to a statement on that line).
    emitRaw(cat(lbl, ": xdata ", count));
}

void MCS51Codegen::declareGlobalTemp(const std::string &lbl, long initValue, int width) {
    allocXdata(lbl, width);
    auto v = static_cast<unsigned long long>(initValue);
    initCode_ << "    mov dptr, #" << lbl << "\n";
    for (int i = 0; i < width; i++) {
        if (i != 0) initCode_ << "    inc dptr\n";
        initCode_ << "    mov a, #" << ((v >> (8 * i)) & 0xFF) << "\n    movx @dptr, a\n";
    }
}

void MCS51Codegen::declareGlobalStruct(const std::string &lbl, int size) {
    allocXdata(lbl, size);
    if (size == 0) return;
    initCode_ << "    mov dptr, #" << lbl << "\n    clr a\n";
    for (int i = 0; i < size; i++) {
        if (i != 0) initCode_ << "    inc dptr\n";
        initCode_ << "    movx @dptr, a\n";
    }
}

// Writes array element `e` into the XDATA cell at `elemExpr`, exactly `elemWidth` bytes. A
// symbol element (address of a function/global) is a full 2-byte address regardless of
// `elemWidth`.
void MCS51Codegen::genArrayElementInit(const std::string &elemExpr, int elemWidth, const ir::ArrayInitElem &e) {
    if (e.isSymbol) {
        initCode_ << "    mov dptr, #" << (e.func ? label(e.func) : label(e.slot)) << "\n";
        initCode_ << "    mov _bc, dpl\n    mov _bc+1, dph\n";
        initCode_ << "    mov dptr, #" << elemExpr << "\n";
        initCode_ << "    mov a, _bc\n    movx @dptr, a\n";
        initCode_ << "    inc dptr\n";
        initCode_ << "    mov a, _bc+1\n    movx @dptr, a\n";
        return;
    }
    uint16_t v16 = static_cast<uint16_t>(e.value);
    initCode_ << "    mov dptr, #" << elemExpr << "\n";
    initCode_ << "    mov a, #" << (v16 & 0xFF) << "\n    movx @dptr, a\n";
    if (elemWidth == 1) return;
    initCode_ << "    inc dptr\n";
    initCode_ << "    mov a, #" << ((v16 >> 8) & 0xFF) << "\n    movx @dptr, a\n";
}

void MCS51Codegen::declareGlobalArray(const std::string &lbl, int arraySize, int elemWidth,
                                       const std::vector<ir::ArrayInitElem> &values) {
    allocXdata(lbl, arraySize * elemWidth);
    for (int i = 0; i < arraySize; i++) {
        // `lbl+<byte offset>` stays one relocatable expression.
        std::string elemExpr = (i == 0) ? lbl : lbl + "+" + std::to_string(i * elemWidth);
        static const ir::ArrayInitElem kZero{};
        const ir::ArrayInitElem &e = (static_cast<size_t>(i) < values.size()) ? values[i] : kZero;
        genArrayElementInit(elemExpr, elemWidth, e);
    }
}

void MCS51Codegen::copy16(const std::string &dst, const std::string &src) {
    emit("mov", cat(dst, ", ", src));
    emit("mov", cat(dst, "+1, ", src, "+1"));
}

void MCS51Codegen::loadXdata(const std::string &dstReg, const std::string &xdataExpr, int width, bool isUnsigned) {
    emit("mov", cat("dptr, #", xdataExpr));
    emit("movx", "a, @dptr");
    emit("mov", cat(dstReg, ", a"));
    if (width == 1) {
        extendByte(dstReg, isUnsigned);
        return;
    }
    emit("inc", "dptr");
    emit("movx", "a, @dptr");
    emit("mov", cat(dstReg, "+1, a"));
}

void MCS51Codegen::storeXdata(const std::string &xdataExpr, const std::string &srcReg, int width) {
    emit("mov", cat("dptr, #", xdataExpr));
    emit("mov", cat("a, ", srcReg));
    emit("movx", "@dptr, a");
    if (width == 1) return;
    emit("inc", "dptr");
    emit("mov", cat("a, ", srcReg, "+1"));
    emit("movx", "@dptr, a");
}

void MCS51Codegen::loadXdataAddress(const std::string &dstReg, const std::string &xdataExpr) {
    emit("mov", cat("dptr, #", xdataExpr));
    emit("mov", "a, dpl");
    emit("mov", cat(dstReg, ", a"));
    emit("mov", "a, dph");
    emit("mov", cat(dstReg, "+1, a"));
}

void MCS51Codegen::loadCodeAddress(const std::string &dstReg, const std::string &codeExpr) {
    emit("mov", cat("dptr, #", codeExpr));
    emit("mov", "a, dpl");
    emit("mov", cat(dstReg, ", a"));
    emit("mov", "a, dph");
    emit("mov", cat(dstReg, "+1, a"));
}

// Loads DPTR from `_ptr` and writes `srcReg`'s low `width` bytes there
// one MOVX at a time, without disturbing `_ptr`.
void MCS51Codegen::storeIndirect(const std::string &srcReg, int width) {
    emit("mov", "dpl, _ptr");
    emit("mov", "dph, _ptr+1");
    emit("mov", cat("a, ", srcReg));
    emit("movx", "@dptr, a");
    if (width == 1) return;
    emit("inc", "dptr");
    emit("mov", cat("a, ", srcReg, "+1"));
    emit("movx", "@dptr, a");
}

// A must hold `reg`'s low byte. RLC moves its sign bit into C, and SUBB A,ACC then leaves
// 0 - C: 0x00 or 0xFF.
void MCS51Codegen::extendByte(const std::string &reg, bool isUnsigned) {
    if (isUnsigned) {
        emit("mov", cat(reg, "+1, #0"));
        return;
    }
    emit("rlc", "a");
    emit("subb", "a, acc");
    emit("mov", cat(reg, "+1, a"));
}

void MCS51Codegen::loadIndirect(const std::string &dstReg, int width, bool isUnsigned) {
    emit("mov", "dpl, _ptr");
    emit("mov", "dph, _ptr+1");
    emit("movx", "a, @dptr");
    emit("mov", cat(dstReg, ", a"));
    if (width == 1) {
        extendByte(dstReg, isUnsigned);
        return;
    }
    emit("inc", "dptr");
    emit("movx", "a, @dptr");
    emit("mov", cat(dstReg, "+1, a"));
}

void MCS51Codegen::addImm16(const std::string &reg, int value) {
    uint16_t v16 = static_cast<uint16_t>(value);
    emit("mov", cat("a, ", reg));
    emit("add", cat("a, #", v16 & 0xFF));
    emit("mov", cat(reg, ", a"));
    emit("mov", cat("a, ", reg, "+1"));
    emit("addc", cat("a, #", (v16 >> 8) & 0xFF));
    emit("mov", cat(reg, "+1, a"));
}

void MCS51Codegen::subImm16(const std::string &reg, int value) {
    uint16_t v16 = static_cast<uint16_t>(value);
    emit("mov", cat("a, ", reg));
    emit("clr", "c");
    emit("subb", cat("a, #", v16 & 0xFF));
    emit("mov", cat(reg, ", a"));
    emit("mov", cat("a, ", reg, "+1"));
    emit("subb", cat("a, #", (v16 >> 8) & 0xFF));
    emit("mov", cat(reg, "+1, a"));
}

void MCS51Codegen::loadFrameAddress(const std::string &dstReg, const ir::Slot *slot) {
    copy16(dstReg, "_fp");
    // A Param's position is a plain word index; a Local's
    // `frameOffset` is a byte offset (1-based from 2), placed right
    // after the params region.
    int byteOffset = (slot->kind == ir::SlotKind::Param) ? slot->paramIndex * 2
                                                           : (curParamCount_ * 2 + slot->frameOffset - 2);
    if (byteOffset != 0) addImm16(dstReg, byteOffset);
}

void MCS51Codegen::pushFrameWord(const std::string &srcReg) {
    emit("mov", "dpl, _ssp");
    emit("mov", "dph, _ssp+1");
    emit("mov", cat("a, ", srcReg));
    emit("movx", "@dptr, a");
    emit("inc", "dptr");
    emit("mov", cat("a, ", srcReg, "+1"));
    emit("movx", "@dptr, a");
    addImm16("_ssp", 2);
}

void MCS51Codegen::genPrologue(const ir::Function *fn) {
    emit("push", "_fp");
    emit("push", "_fp+1");
    copy16("_fp", "_ssp");
    int nparams = static_cast<int>(fn->params.size());
    if (nparams > 0) subImm16("_fp", nparams * 2);
    if (fn->frameSize > 0) addImm16("_ssp", fn->frameSize);
    curParamCount_ = nparams;
}

void MCS51Codegen::genEpilogue() {
    copy16("_ssp", "_fp");
    emit("pop", "_fp+1");
    emit("pop", "_fp");
}

void MCS51Codegen::loadArrayElemValue(const ir::ArrayInitElem &e) {
    if (e.isSymbol) {
        if (e.func) {
            loadCodeAddress("_ac", label(e.func));
        } else {
            loadXdataAddress("_ac", label(e.slot));
        }
        return;
    }
    uint16_t v16 = static_cast<uint16_t>(e.value);
    emit("mov", cat("a, #", v16 & 0xFF));
    emit("mov", "_ac, a");
    emit("mov", cat("a, #", (v16 >> 8) & 0xFF));
    emit("mov", "_ac+1, a");
}

void MCS51Codegen::genLocalArrayInit(const ir::Slot *slot) {
    int elemWidth = widthOfType(slot->type);
    loadFrameAddress("_bc", slot);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        copy16("_ptr", "_bc");
        if (i != 0) addImm16("_ptr", static_cast<int>(i) * elemWidth);
        loadArrayElemValue(slot->arrayInit[i]);
        storeIndirect("_ac", elemWidth);
    }
}

void MCS51Codegen::safeBranch(const std::string &branchMnemonic, const std::string &targetIfTaken,
                               const std::string &targetIfNot) {
    std::string Lnear = newLabel();
    emit(branchMnemonic, Lnear);
    emit("ljmp", targetIfNot);
    emitLabel(Lnear);
    emit("ljmp", targetIfTaken);
}

void MCS51Codegen::safeDjnz(const std::string &counterReg, const std::string &targetIfNonzero,
                             const std::string &targetIfZero) {
    std::string Lnear = newLabel();
    emit("djnz", cat(counterReg, ", ", Lnear));
    emit("ljmp", targetIfZero);
    emitLabel(Lnear);
    emit("ljmp", targetIfNonzero);
}

std::string MCS51Codegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    // mainFn is only null in object mode, for a file that doesn't
    // define `main` itself.

    // --dump-asm wants one file per input, not one combined dump - see
    // AlphaCodegen.cpp's own generate() for the pattern this mirrors
    // (tellp()-position ranges into code_, sliced into perFileAsm_ at
    // the end). initCode_'s own content is never substr'd directly -
    // it's spliced into code_ exactly once below (at `_start`, or in
    // object mode into this file's `__init` routine).
    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;

    // Pre-pass: every global's XDATA address is assigned up front,
    // before any code is generated, so a Var read has it regardless
    // of textual order. Locals/Params need no pre-pass: their storage
    // comes from the shared `__frame_stack` buffer at a
    // runtime-computed offset, never a per-slot XDATA label.
    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        // An external global isn't defined in this file; skipping it
        // keeps this file's XDATA layout from wasting space on it.
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t codeStart = static_cast<size_t>(code_.tellp());
        const std::string lbl = label(slot.get());
        if (slot->arraySize > 0) {
            declareGlobalArray(lbl, slot->arraySize, widthOfType(slot->type), slot->arrayInit);
        } else if (isAggregateValue(slot->type)) {
            declareGlobalStruct(lbl, slot->type.structSize);
        } else {
            declareGlobalTemp(lbl, slot->hasInit ? slot->initValue : 0, widthOfType(slot->type));
        }
        codeRanges.push_back({slot->sourceFile, codeStart, static_cast<size_t>(code_.tellp())});
    }
    // In object mode the linker's entry object owns the frame stack and runs each object's
    // `__init` routine (see MCS51LinkerFactory.cpp).
    if (!objectMode) allocXdata(kFrameStackLabel, kFrameStackBytes);

    emitRaw(cat("org ", kMCS51BaseAddress));
    emitVerbatim(kMCS51PseudoRegisterEquates);
    emitRaw("");

    if (!objectMode) {
        size_t codeStart = static_cast<size_t>(code_.tellp());
        emitLabel("_start");
        emit("mov", cat("sp, #", kMCS51StackPointerInit));
        loadXdataAddress("_ssp", kFrameStackLabel);
        code_ << initCode_.str();
        emit("lcall", label(mainFn));
        // The result stays in `_ac`; its low byte is also left in A.
        emit("mov", "a, _ac");
        emitLabel("halt");
        emit("ljmp", "halt");
        emitRaw("");
        codeRanges.push_back({mainFn->sourceFile, codeStart, static_cast<size_t>(code_.tellp())});
    } else if (!initCode_.str().empty()) {
        size_t codeStart = static_cast<size_t>(code_.tellp());
        emitLabel(kMCS51InitLabel);
        code_ << initCode_.str();
        emit("ret");
        emitRaw("");
        if (!prog.functionBodies.empty()) {
            codeRanges.push_back({prog.functionBodies.front().func->sourceFile, codeStart,
                                  static_cast<size_t>(code_.tellp())});
        }
    }

    for (const auto &fb : prog.functionBodies) {
        size_t codeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, codeStart, static_cast<size_t>(code_.tellp())});
    }

    std::string codeStr = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);

    return code_.str();
}

std::map<std::string, std::string> MCS51Codegen::perFileAsm() const { return perFileAsm_; }

void MCS51Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    genPrologue(fn.func);
    genStmt(*fn.body);
    genEpilogue();
    emit("ret");
    emitRaw("");
}

void MCS51Codegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            emit("mov", "a, _ac");
            emit("orl", "a, _ac+1");
            std::string Lthen = newLabel();
            std::string Lelse = s.elseStmt ? newLabel() : "";
            std::string Ldone = newLabel();
            safeBranch("jz", s.elseStmt ? Lelse : Ldone, Lthen);
            emitLabel(Lthen);
            genStmt(*s.thenStmt);
            emit("ljmp", Ldone);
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
            emit("mov", "a, _ac");
            emit("orl", "a, _ac+1");
            safeBranch("jz", Lend, Lbody);
            emitLabel(Lbody);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("ljmp", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("ljmp", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("ljmp", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            // Early exit: genFunction()'s fall-through epilogue never
            // runs for this path, so the teardown is inlined here.
            genEpilogue();
            emit("ret");
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                loadFrameAddress("_ptr", s.declSlot);
                storeIndirect("_ac", widthOfType(s.declSlot->type));
            }
            // No "else" case for a bare, uninitialized scalar: its
            // frame word already exists (reserved by genPrologue()'s
            // `_ssp` bump), holding whatever garbage was there until
            // something assigns it.
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            // `__asmline` lets MCS51Assembler.cpp report an error inside the block against its C
            // source line.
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
            emit("ljmp", irLabel(s.labelId));
            return;
        }
    }
}

void MCS51Codegen::requireNarrow(const ir::Expr &e) const {
    if (widthOfType(e.type) > 2) {
        err(e.line, "'long'/'long long' arithmetic isn't supported on this target");
    }
}

void MCS51Codegen::genExpr(const ir::Expr &e) {
    requireNarrow(e);
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            uint16_t v16 = static_cast<uint16_t>(e.intValue);
            emit("mov", cat("a, #", v16 & 0xFF));
            emit("mov", "_ac, a");
            emit("mov", cat("a, #", (v16 >> 8) & 0xFF));
            emit("mov", "_ac+1, a");
            return;
        }
        case ir::ExprKind::Var: {
            // A Global's value sits at a compile-time label; a
            // Local/Param's sits at an `_fp`-relative frame address.
            if (e.slot->kind == ir::SlotKind::Global) {
                loadXdata("_ac", label(e.slot), widthOfType(e.slot->type), e.slot->type.isUnsigned);
            } else {
                loadFrameAddress("_ptr", e.slot);
                loadIndirect("_ac", widthOfType(e.slot->type), e.slot->type.isUnsigned);
            }
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {  // slot[idx] = rhs
                genIndexAddr(e.slot, *e.lhs);  // ptr = target XDATA address
                // Save `_ptr` across evaluating rhs (which might itself
                // reuse `_ptr`) via real PUSH/POP direct.
                emit("push", "_ptr");
                emit("push", "_ptr+1");
                genExpr(*e.rhs);
                emit("pop", "_ptr+1");
                emit("pop", "_ptr");
                storeIndirect("_ac", widthOfType(e.slot->type));
                return;
            }
            if (e.slot->kind == ir::SlotKind::Global) {
                genExpr(*e.rhs);
                storeXdata(label(e.slot), "_ac", widthOfType(e.slot->type));
                return;
            }
            loadFrameAddress("_ptr", e.slot);
            emit("push", "_ptr");
            emit("push", "_ptr+1");
            genExpr(*e.rhs);
            emit("pop", "_ptr+1");
            emit("pop", "_ptr");
            storeIndirect("_ac", widthOfType(e.slot->type));
            return;
        }
        case ir::ExprKind::DerefAssign: {
            genExpr(*e.lhs);  // ac = pointer value
            copy16("_ptr", "_ac");
            emit("push", "_ptr");
            emit("push", "_ptr+1");
            genExpr(*e.rhs);
            emit("pop", "_ptr+1");
            emit("pop", "_ptr");
            storeIndirect("_ac", widthOfType(e.type));
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);  // ptr = target XDATA address
                genCompoundThroughPtr(e);
                return;
            }
            if (e.slot->kind == ir::SlotKind::Global) {
                genExpr(*e.rhs);     // ac = rhs
                copy16("_dx", "_ac");  // dx = rhs, held (nothing else evaluates a genExpr() before it's consumed)
                loadXdata("_ac", label(e.slot), widthOfType(e.slot->type), e.slot->type.isUnsigned);  // ac = old
                copy16("_bc", "_ac");               // bc = old - genCompoundOp()'s own precondition
                if (e.yieldOld) {
                    emit("push", "_ac");
                    emit("push", "_ac+1");
                }
                copy16("_ac", "_dx");  // ac = rhs - genCompoundOp()'s own other precondition
                genCompoundOp(e.op, e.type, compoundDivUnsigned(e));
                narrowAcTo(e.type);
                storeXdata(label(e.slot), "_ac", widthOfType(e.slot->type));
                if (e.yieldOld) {
                    emit("pop", "_ac+1");
                    emit("pop", "_ac");
                }
                return;
            }
            loadFrameAddress("_ptr", e.slot);
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);  // ac = pointer value
            copy16("_ptr", "_ac");
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            emit("mov", "a, _ac");
            emit("orl", "a, _ac+1");
            std::string Lthen = newLabel();
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            safeBranch("jz", Lelse, Lthen);
            emitLabel(Lthen);
            genExpr(*e.rhs);
            emit("ljmp", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                genExpr(*e.rhs);
                emit("mov", "a, #0");
                emit("clr", "c");
                emit("subb", "a, _ac");
                emit("mov", "_ac, a");
                emit("mov", "a, #0");
                emit("subb", "a, _ac+1");
                emit("mov", "_ac+1, a");
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);  // ac = pointer value
                copy16("_ptr", "_ac");
                loadIndirect("_ac", widthOfType(e.type), e.type.isUnsigned);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("mov", "a, _ac");
                emit("xrl", "a, #255");
                emit("mov", "_ac, a");
                emit("mov", "a, _ac+1");
                emit("xrl", "a, #255");
                emit("mov", "_ac+1, a");
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            // Each argument is computed and pushed onto the shared
            // frame stack positionally; the callee's genPrologue()
            // picks these words back up as its `_fp`-relative Params.
            for (size_t i = 0; i < e.args.size(); i++) {
                genExpr(*e.args[i]);
                pushFrameWord("_ac");
            }
            emit("lcall", label(e.func));
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same frame-stack argument convention as the Call case above - each
            // argument computed and pushed positionally before the callee's own
            // genPrologue() picks them back up. The callee's own address (e.lhs)
            // is evaluated LAST, after every argument, since genExpr() uses _ac
            // as its own working register and would otherwise clobber it.
            for (size_t i = 0; i < e.args.size(); i++) {
                genExpr(*e.args[i]);
                pushFrameWord("_ac");
            }
            // The real 8051 has no indirect CALL, only `JMP @A+DPTR`
            // (an indirect jump). A call through a computed address is
            // faked by manually pushing a return address (low byte
            // first, matching real LCALL's push order) before jumping,
            // so the callee's `ret` returns here as if LCALL had been used.
            genExpr(*e.lhs);  // ac = the callee's own entry address
            std::string ret = newLabel();
            loadCodeAddress("_bc", ret);  // bc = this call's own return address
            emit("push", "_bc");
            emit("push", "_bc+1");
            emit("mov", "dpl, _ac");
            emit("mov", "dph, _ac+1");  // dptr = callee address
            emit("clr", "a");            // a = 0, so @A+DPTR == DPTR exactly
            emit("jmp", "@a+dptr");
            emitLabel(ret);
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Convert: {
            genConvert(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            // `SETB EA` (IE.7) enables all interrupts, `CLR EA` disables them.
            emit(e.op == "ion" ? "setb" : "clr", "ea");
            return;
        }
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

// Leaves slot[idxExpr]'s effective XDATA address in `_ptr`. If
// `slot->arraySize > 0`, the base is the array's own address
// (loadXdataAddress() for a Global, loadFrameAddress() for a Local);
// otherwise `slot` is a pointer variable, so the base is read from its
// stored value instead. Either way the base ends up in `_bc`, and a
// 16-bit add folds the scaled index into it.
void MCS51Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    int elemWidth = widthOfType(slot->type);
    genExpr(idxExpr);  // ac = index
    // elemWidth is 1/2/4/8 for every scalar this type system produces, so doubling
    // log2(elemWidth) times (real HW has no 16-bit multiply - see genMul()) covers those
    // exactly. A struct's width isn't always a power of two, though (e.g. three `char`
    // members), so any other width falls back to the same software multiply loop genMul()
    // uses (bc * dx -> ac), rather than being silently doubled the wrong number of times.
    int shift = elemWidth == 1 ? 0 : elemWidth == 2 ? 1 : elemWidth == 4 ? 2 : elemWidth == 8 ? 3 : -1;
    if (shift > 0) {
        for (int i = 0; i < shift; i++) {
            emit("clr", "c");
            emit("mov", "a, _ac");
            emit("rlc", "a");
            emit("mov", "_ac, a");
            emit("mov", "a, _ac+1");
            emit("rlc", "a");
            emit("mov", "_ac+1, a");
        }
    } else if (shift < 0) {
        copy16("_bc", "_ac");  // bc = multiplicand (the index)
        uint16_t w16 = static_cast<uint16_t>(elemWidth);
        emit("mov", cat("a, #", w16 & 0xFF));
        emit("mov", "_dx, a");
        emit("mov", cat("a, #", (w16 >> 8) & 0xFF));
        emit("mov", "_dx+1, a");  // dx = multiplier (the width)
        emit("mov", "a, #0");
        emit("mov", "_ac, a");
        emit("mov", "a, #0");
        emit("mov", "_ac+1, a");  // ac = product = 0
        emit("mov", "a, #16");
        emit("mov", "_cx, a");
        std::string Lloop = newLabel(), Ladd = newLabel(), Lskipadd = newLabel(), Ldone = newLabel();
        emitLabel(Lloop);
        emit("mov", "a, _dx");
        emit("anl", "a, #1");
        safeBranch("jnz", Ladd, Lskipadd);
        emitLabel(Ladd);
        emit("mov", "a, _bc");
        emit("add", "a, _ac");
        emit("mov", "_ac, a");
        emit("mov", "a, _bc+1");
        emit("addc", "a, _ac+1");
        emit("mov", "_ac+1, a");
        emitLabel(Lskipadd);
        emit("clr", "c");
        emit("mov", "a, _bc");
        emit("rlc", "a");
        emit("mov", "_bc, a");
        emit("mov", "a, _bc+1");
        emit("rlc", "a");
        emit("mov", "_bc+1, a");
        emit("clr", "c");
        emit("mov", "a, _dx+1");
        emit("rrc", "a");
        emit("mov", "_dx+1, a");
        emit("mov", "a, _dx");
        emit("rrc", "a");
        emit("mov", "_dx, a");
        safeDjnz("_cx", Lloop, Ldone);
        emitLabel(Ldone);
    }
    bool isGlobal = slot->kind == ir::SlotKind::Global;
    if (slot->arraySize > 0) {
        if (isGlobal) {
            loadXdataAddress("_bc", label(slot));
        } else {
            loadFrameAddress("_bc", slot);
        }
    } else if (isGlobal) {
        loadXdata("_bc", label(slot), 2, /*isUnsigned=*/true);
    } else {
        loadFrameAddress("_ptr", slot);
        loadIndirect("_bc", 2, /*isUnsigned=*/true);
    }
    emit("clr", "c");
    emit("mov", "a, _bc");
    emit("add", "a, _ac");
    emit("mov", "_ptr, a");
    emit("mov", "a, _bc+1");
    emit("addc", "a, _ac+1");
    emit("mov", "_ptr+1, a");
}

void MCS51Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadIndirect("_ac", widthOfType(e.slot->type), e.slot->type.isUnsigned);
}

void MCS51Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        if (operand.slot->kind == ir::SlotKind::Global) {
            loadXdataAddress("_ac", label(operand.slot));
        } else {
            loadFrameAddress("_ac", operand.slot);
        }
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        copy16("_ac", "_ptr");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        loadCodeAddress("_ac", label(operand.func));
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void MCS51Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    if (op == "+" || op == "-") {
        genExpr(*e.lhs);
        emit("push", "_ac");
        emit("push", "_ac+1");
        genExpr(*e.rhs);
        emit("pop", "_bc+1");
        emit("pop", "_bc");  // bc = lhs
        if (op == "+") {
            emit("mov", "a, _bc");
            emit("add", "a, _ac");
            emit("mov", "_ac, a");
            emit("mov", "a, _bc+1");
            emit("addc", "a, _ac+1");
            emit("mov", "_ac+1, a");
        } else {
            emit("mov", "a, _bc");
            emit("clr", "c");
            emit("subb", "a, _ac");
            emit("mov", "_ac, a");
            emit("mov", "a, _bc+1");
            emit("subb", "a, _ac+1");
            emit("mov", "_ac+1, a");
        }
        return;
    }
    if (op == "*") {
        genMul(*e.lhs, *e.rhs);
        return;
    }
    if (op == "/") {
        genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/false, e.lhs->type.isUnsigned);
        return;
    }
    if (op == "%") {
        genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/true, e.lhs->type.isUnsigned);
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        genExpr(*e.lhs);
        emit("push", "_ac");
        emit("push", "_ac+1");
        genExpr(*e.rhs);
        emit("pop", "_bc+1");
        emit("pop", "_bc");
        const char *insn = (op == "&") ? "anl" : (op == "|") ? "orl" : "xrl";
        emit("mov", "a, _bc");
        emit(insn, "a, _ac");
        emit("mov", "_ac, a");
        emit("mov", "a, _bc+1");
        emit(insn, "a, _ac+1");
        emit("mov", "_ac+1, a");
        return;
    }
    if (op == "<<" || op == ">>") {
        genShift(*e.lhs, *e.rhs, op == "<<", e.lhs->type.isUnsigned);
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
    genCompare(op, *e.lhs, *e.rhs, e.lhs->type.isUnsigned);
}

// Loops `rhs` times via DJNZ, guarded by an upfront zero check: DJNZ
// decrements before testing, so shift-by-zero must be caught before
// entering the loop body, not after.
void MCS51Codegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("push", "_ac");
    emit("push", "_ac+1");
    genExpr(rhs);
    emit("mov", "a, _ac");
    emit("mov", "_cx, a");  // cx = shift count (always small; low byte is enough)
    emit("pop", "_bc+1");
    emit("pop", "_bc");
    copy16("_ac", "_bc");  // ac = value to shift
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("mov", "a, _cx");
    safeBranch("jz", Ldone, Lbody);
    emitLabel(Lbody);
    if (isLeft) {
        emit("clr", "c");
        emit("mov", "a, _ac");
        emit("rlc", "a");
        emit("mov", "_ac, a");
        emit("mov", "a, _ac+1");
        emit("rlc", "a");
        emit("mov", "_ac+1, a");
    } else if (isUnsigned) {
        // Carry is cleared first, so RRC's top-bit fill is always 0.
        emit("clr", "c");
        emit("mov", "a, _ac+1");
        emit("rrc", "a");
        emit("mov", "_ac+1, a");
        emit("mov", "a, _ac");
        emit("rrc", "a");
        emit("mov", "_ac, a");
    } else {
        // The sign bit is carried into the carry flag first (via a
        // left rotate), so the RRC that follows fills the vacated top
        // bit with the operand's sign instead of 0.
        emit("mov", "a, _ac+1");
        emit("rlc", "a");
        emit("mov", "a, _ac+1");
        emit("rrc", "a");
        emit("mov", "_ac+1, a");
        emit("mov", "a, _ac");
        emit("rrc", "a");
        emit("mov", "_ac, a");
    }
    safeDjnz("_cx", Lloop, Ldone);
    emitLabel(Ldone);
}

// `_ac` is always a plain 16-bit word, so a same-width conversion is a
// pure reinterpretation - nothing to do. Narrowing to `char` masks off
// the high byte and, for a signed target, sign-extends bit 7 across
// it, so a `char` value always arrives already correctly extended
// (making a later widen-from-`char` a pure pass-through).
void MCS51Codegen::genConvert(const ir::Expr &e) {
    genExpr(*e.lhs);
    if (widthOfType(e.type) != 1) return;
    narrowAcTo(e.type);
}

const ir::Expr &MCS51Codegen::stripWideningConvert(const ir::Expr &e) const {
    if (e.kind == ir::ExprKind::Convert && widthOfType(e.type) != 1 && widthOfType(e.lhs->type) == 1) {
        return *e.lhs;
    }
    return e;
}

// `MUL AB` computes an exact unsigned 8x8->16 product directly in hardware
// (low byte left in A, high byte in B), matching this case exactly: both
// operands narrow enough to fit A and B, and the full 16-bit product kept
// rather than truncated. A signed operand's full product depends on sign,
// which `MUL AB` doesn't account for, so this only applies when both
// operands are unsigned.
void MCS51Codegen::genNarrowMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("push", "_ac");
    genExpr(rhs);
    emit("mov", "a, _ac");
    emit("mov", "b, a");  // b = rhs
    emit("pop", "_ac");
    emit("mov", "a, _ac");
    emit("mul", "ab");  // a = lhs; after mul: a = low byte, b = high byte of product
    emit("mov", "_ac, a");
    emit("mov", "a, b");
    emit("mov", "_ac+1, a");
}

// Shift-and-add multiply (real `MUL AB` is only 8x8->16, too narrow
// for 16-bit `int`): `_bc` is the multiplicand (shifted left), `_dx` the
// multiplier (shifted right, consumed one bit at a time), `_ac` the
// product, `_cx` a fixed 16-iteration counter. The low 16 bits of a two's-complement product
// don't depend on the operands' signs, so this serves signed and unsigned `int` alike.
void MCS51Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    const ir::Expr &nl = stripWideningConvert(lhs);
    const ir::Expr &nr = stripWideningConvert(rhs);
    if (widthOfType(nl.type) == 1 && nl.type.isUnsigned && widthOfType(nr.type) == 1 && nr.type.isUnsigned) {
        genNarrowMul(nl, nr);
        return;
    }
    genExpr(lhs);
    emit("push", "_ac");
    emit("push", "_ac+1");
    genExpr(rhs);
    copy16("_dx", "_ac");  // dx = multiplier
    emit("pop", "_bc+1");
    emit("pop", "_bc");  // bc = multiplicand
    emit("mov", "a, #0");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");  // ac = product = 0
    emit("mov", "a, #16");
    emit("mov", "_cx, a");
    std::string Lloop = newLabel(), Ladd = newLabel(), Lskipadd = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("mov", "a, _dx");
    emit("anl", "a, #1");
    safeBranch("jnz", Ladd, Lskipadd);
    emitLabel(Ladd);
    emit("mov", "a, _bc");
    emit("add", "a, _ac");
    emit("mov", "_ac, a");
    emit("mov", "a, _bc+1");
    emit("addc", "a, _ac+1");
    emit("mov", "_ac+1, a");
    emitLabel(Lskipadd);
    emit("clr", "c");
    emit("mov", "a, _bc");
    emit("rlc", "a");
    emit("mov", "_bc, a");
    emit("mov", "a, _bc+1");
    emit("rlc", "a");
    emit("mov", "_bc+1, a");
    emit("clr", "c");
    emit("mov", "a, _dx+1");
    emit("rrc", "a");
    emit("mov", "_dx+1, a");
    emit("mov", "a, _dx");
    emit("rrc", "a");
    emit("mov", "_dx, a");
    safeDjnz("_cx", Lloop, Ldone);
    emitLabel(Ldone);
}

void MCS51Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("push", "_ac");
    emit("push", "_ac+1");
    genExpr(rhs);
    copy16("_bc", "_ac");
    emit("pop", "_dx+1");
    emit("pop", "_dx");
    emitDivModCore(isUnsigned, wantRemainder);
}

void MCS51Codegen::negate16(const std::string &cell) {
    emit("clr", "c");
    emit("clr", "a");
    emit("subb", cat("a, ", cell));
    emit("mov", cat(cell, ", a"));
    emit("clr", "a");
    emit("subb", cat("a, ", cell, "+1"));
    emit("mov", cat(cell, "+1, a"));
}

// 16-step shift-and-subtract division (`DIV AB` is only 8/8): `_dx` shifts left into the
// remainder `_cx` while the quotient's bits shift into `_dx` from the right. A trial subtraction
// of the divisor `_bc` is kept when it doesn't borrow, or when the remainder's shift overflowed
// 16 bits (saved in PSW.F0). A signed operation divides the magnitudes; `_sg` bit 0 then negates
// the remainder (the dividend's sign) and bit 1 the quotient (the signs differ). Division by
// zero yields quotient 0xFFFF and the dividend as remainder. Every branch target here lies
// within the short sequence itself, so the rel8 forms always reach.
void MCS51Codegen::emitDivModCore(bool isUnsigned, bool wantRemainder) {
    if (!isUnsigned) {
        std::string L1 = newLabel(), L2 = newLabel();
        emit("mov", "_sg, #0");
        emit("mov", "a, _dx+1");
        emit("jnb", cat("acc.7, ", L1));
        emit("mov", "_sg, #3");
        negate16("_dx");
        emitLabel(L1);
        emit("mov", "a, _bc+1");
        emit("jnb", cat("acc.7, ", L2));
        emit("xrl", "_sg, #2");
        negate16("_bc");
        emitLabel(L2);
    }
    std::string Lloop = newLabel(), Ltake = newLabel(), Lskip = newLabel();
    emit("mov", "_cx, #0");
    emit("mov", "_cx+1, #0");
    emit("mov", "_lc, #16");
    emitLabel(Lloop);
    emit("clr", "c");
    for (const char *cell : {"_dx", "_dx+1", "_cx", "_cx+1"}) {
        emit("mov", cat("a, ", cell));
        emit("rlc", "a");
        emit("mov", cat(cell, ", a"));
    }
    emit("mov", "f0, c");
    emit("clr", "c");
    emit("mov", "a, _cx");
    emit("subb", "a, _bc");
    emit("mov", "b, a");
    emit("mov", "a, _cx+1");
    emit("subb", "a, _bc+1");
    emit("jb", cat("f0, ", Ltake));
    emit("jc", Lskip);
    emitLabel(Ltake);
    emit("mov", "_cx+1, a");
    emit("mov", "_cx, b");
    emit("orl", "_dx, #1");
    emitLabel(Lskip);
    emit("djnz", cat("_lc, ", Lloop));
    if (!isUnsigned) {
        std::string L3 = newLabel(), L4 = newLabel();
        emit("mov", "a, _sg");
        emit("jnb", cat("acc.1, ", L3));
        negate16("_dx");
        emitLabel(L3);
        emit("mov", "a, _sg");
        emit("jnb", cat("acc.0, ", L4));
        negate16("_cx");
        emitLabel(L4);
    }
    copy16("_ac", wantRemainder ? "_cx" : "_dx");
}

// `x /= y` divides in the usual-arithmetic-conversion type of x and y: unsigned only when one of
// them is an unsigned type at least as wide as `int` (a narrower one promotes to `int`). IRBuilder
// has already converted y to x's type, so y's own type is the one under that Convert.
bool MCS51Codegen::compoundDivUnsigned(const ir::Expr &e) const {
    auto wideUnsigned = [&](Type t) { return t.isUnsigned && widthOfType(t) >= 2; };
    const ir::Expr &rhs = e.rhs->kind == ir::ExprKind::Convert ? *e.rhs->lhs : *e.rhs;
    return wideUnsigned(e.type) || wideUnsigned(rhs.type);
}

// Precondition: `_bc` holds `old`, `_ac` holds `rhs`. Leaves the raw new
// value in `_ac`.
void MCS51Codegen::genCompoundOp(const std::string &op, Type type, bool divUnsigned) {
    if (op == "+") {
        emit("mov", "a, _bc");
        emit("add", "a, _ac");
        emit("mov", "_ac, a");
        emit("mov", "a, _bc+1");
        emit("addc", "a, _ac+1");
        emit("mov", "_ac+1, a");
        return;
    }
    if (op == "-") {
        emit("mov", "a, _bc");
        emit("clr", "c");
        emit("subb", "a, _ac");
        emit("mov", "_ac, a");
        emit("mov", "a, _bc+1");
        emit("subb", "a, _ac+1");
        emit("mov", "_ac+1, a");
        return;
    }
    if (op == "*") {
        copy16("_dx", "_ac");  // dx = multiplier (rhs) - bc already holds the multiplicand (old)
        emit("mov", "a, #0");
        emit("mov", "_ac, a");
        emit("mov", "a, #0");
        emit("mov", "_ac+1, a");  // ac = product = 0
        emit("mov", "a, #16");
        emit("mov", "_cx, a");
        std::string Lloop = newLabel(), Ladd = newLabel(), Lskipadd = newLabel(), Ldone = newLabel();
        emitLabel(Lloop);
        emit("mov", "a, _dx");
        emit("anl", "a, #1");
        safeBranch("jnz", Ladd, Lskipadd);
        emitLabel(Ladd);
        emit("mov", "a, _bc");
        emit("add", "a, _ac");
        emit("mov", "_ac, a");
        emit("mov", "a, _bc+1");
        emit("addc", "a, _ac+1");
        emit("mov", "_ac+1, a");
        emitLabel(Lskipadd);
        emit("clr", "c");
        emit("mov", "a, _bc");
        emit("rlc", "a");
        emit("mov", "_bc, a");
        emit("mov", "a, _bc+1");
        emit("rlc", "a");
        emit("mov", "_bc+1, a");
        emit("clr", "c");
        emit("mov", "a, _dx+1");
        emit("rrc", "a");
        emit("mov", "_dx+1, a");
        emit("mov", "a, _dx");
        emit("rrc", "a");
        emit("mov", "_dx, a");
        safeDjnz("_cx", Lloop, Ldone);
        emitLabel(Ldone);
        return;
    }
    if (op == "/" || op == "%") {
        copy16("_dx", "_bc");
        copy16("_bc", "_ac");
        emitDivModCore(divUnsigned, op == "%");
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = (op == "&") ? "anl" : (op == "|") ? "orl" : "xrl";
        emit("mov", "a, _bc");
        emit(insn, "a, _ac");
        emit("mov", "_ac, a");
        emit("mov", "a, _bc+1");
        emit(insn, "a, _ac+1");
        emit("mov", "_ac+1, a");
        return;
    }
    // "<<" or ">>"
    emit("mov", "a, _ac");
    emit("mov", "_cx, a");  // cx = shift count (rhs's own low byte) - ac about to be overwritten
    copy16("_ac", "_bc");  // ac = value to shift (old)
    bool isLeft = op == "<<";
    bool isUnsigned = type.isUnsigned;
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("mov", "a, _cx");
    safeBranch("jz", Ldone, Lbody);
    emitLabel(Lbody);
    if (isLeft) {
        emit("clr", "c");
        emit("mov", "a, _ac");
        emit("rlc", "a");
        emit("mov", "_ac, a");
        emit("mov", "a, _ac+1");
        emit("rlc", "a");
        emit("mov", "_ac+1, a");
    } else if (isUnsigned) {
        emit("clr", "c");
        emit("mov", "a, _ac+1");
        emit("rrc", "a");
        emit("mov", "_ac+1, a");
        emit("mov", "a, _ac");
        emit("rrc", "a");
        emit("mov", "_ac, a");
    } else {
        emit("mov", "a, _ac+1");
        emit("rlc", "a");
        emit("mov", "a, _ac+1");
        emit("rrc", "a");
        emit("mov", "_ac+1, a");
        emit("mov", "a, _ac");
        emit("rrc", "a");
        emit("mov", "_ac, a");
    }
    safeDjnz("_cx", Lloop, Ldone);
    emitLabel(Ldone);
}

// `_ptr` holds the resolved address on entry; stashed on the real
// hardware stack while `rhs` is evaluated, since evaluating it might
// itself reuse `_ptr`. `yieldOld`'s `old` value survives on that same
// stack across genCompoundOp()'s own register use.
void MCS51Codegen::genCompoundThroughPtr(const ir::Expr &e) {
    emit("push", "_ptr");
    emit("push", "_ptr+1");  // stash address
    genExpr(*e.rhs);        // ac = rhs
    copy16("_dx", "_ac");     // dx = rhs, held safely until genCompoundOp() consumes it
    emit("pop", "_ptr+1");
    emit("pop", "_ptr");  // ptr = address, restored only now
    loadIndirect("_ac", widthOfType(e.type), e.type.isUnsigned);  // ac = old
    copy16("_bc", "_ac");  // bc = old - genCompoundOp()'s own precondition
    if (e.yieldOld) {
        emit("push", "_ac");
        emit("push", "_ac+1");  // old, surviving genCompoundOp()'s own register use
    }
    copy16("_ac", "_dx");           // ac = rhs - genCompoundOp()'s own other precondition
    genCompoundOp(e.op, e.type, compoundDivUnsigned(e));  // ac = new (raw)
    narrowAcTo(e.type);
    storeIndirect("_ac", widthOfType(e.type));  // stores ac (= new) - ptr untouched since the pop above
    if (e.yieldOld) {
        emit("pop", "_ac+1");
        emit("pop", "_ac");  // ac = old (final result)
    }
}

// Same truncate-then-sign/zero-extend step as genConvert()'s
// int-to-char case; the only width this ever narrows to.
void MCS51Codegen::narrowAcTo(Type to) {
    if (widthOfType(to) != 1) return;
    emit("mov", "a, _ac");
    extendByte("_ac", to.isUnsigned);
}

void MCS51Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    if (op == "==") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/true);
    if (op == "!=") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/false);
    // Every ordering comparison reduces to "is a < b?" by choosing
    // operand order and whether to invert the sense.
    if (op == "<") return emitLessCompare(lhs, rhs, isUnsigned, /*invert=*/false);
    if (op == ">") return emitLessCompare(rhs, lhs, isUnsigned, /*invert=*/false);
    if (op == "<=") return emitLessCompare(rhs, lhs, isUnsigned, /*invert=*/true);
    if (op == ">=") return emitLessCompare(lhs, rhs, isUnsigned, /*invert=*/true);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// a-b (16-bit, borrow chained low into high) is zero iff a==b; the
// final ORL leaves "low result OR high result" in A, zero iff both
// halves were zero (JZ/JNZ test A directly, with no separate zero flag).
void MCS51Codegen::emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual) {
    genExpr(lhs);
    emit("push", "_ac");
    emit("push", "_ac+1");
    genExpr(rhs);
    emit("pop", "_bc+1");
    emit("pop", "_bc");  // bc = lhs
    emit("mov", "a, _bc");
    emit("clr", "c");
    emit("subb", "a, _ac");
    emit("mov", "_dx, a");
    emit("mov", "a, _bc+1");
    emit("subb", "a, _ac+1");
    emit("orl", "a, _dx");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch(wantEqual ? "jz" : "jnz", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("mov", "a, #1");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emit("ljmp", Ldone);
    emitLabel(Lfalse);
    emit("mov", "a, #0");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emitLabel(Ldone);
}

// "a < b" via subtraction. Unsigned: the carry after the chained SUBB
// directly says borrow (a<b) or no borrow (a>=b). Signed uses the "N
// xor V" idiom: ACC.7 after the final SUBB only reflects the true
// signed result once corrected for the real PSW.OV overflow flag, via
// an XRL A,#0x80 applied iff OV is set.
void MCS51Codegen::emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool isUnsigned, bool invert) {
    genExpr(a);
    emit("push", "_ac");
    emit("push", "_ac+1");
    genExpr(b);
    emit("pop", "_bc+1");
    emit("pop", "_bc");  // bc = a
    emit("mov", "a, _bc");
    emit("clr", "c");
    emit("subb", "a, _ac");
    emit("mov", "a, _bc+1");
    emit("subb", "a, _ac+1");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (isUnsigned) {
        safeBranch(invert ? "jnc" : "jc", Ltrue, Lfalse);
    } else {
        std::string Lfixskip = newLabel();
        emit("jnb", cat("ov, ", Lfixskip));
        emit("xrl", "a, #128");
        emitLabel(Lfixskip);
        // ACC.7 now correctly reflects "a < b" (set) / "a >= b" (clear).
        safeBranch(invert ? "jnb acc.7," : "jb acc.7,", Ltrue, Lfalse);
    }
    emitLabel(Ltrue);
    emit("mov", "a, #1");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emit("ljmp", Ldone);
    emitLabel(Lfalse);
    emit("mov", "a, #0");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emitLabel(Ldone);
}

void MCS51Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lcont = newLabel(), Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    emit("mov", "a, _ac");
    emit("orl", "a, _ac+1");
    safeBranch("jz", Lfalse, Lcont);
    emitLabel(Lcont);
    genExpr(rhs);
    emit("mov", "a, _ac");
    emit("orl", "a, _ac+1");
    safeBranch("jz", Lfalse, Ltrue);
    emitLabel(Ltrue);
    emit("mov", "a, #1");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emit("ljmp", Ldone);
    emitLabel(Lfalse);
    emit("mov", "a, #0");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emitLabel(Ldone);
}

void MCS51Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lcont = newLabel(), Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    emit("mov", "a, _ac");
    emit("orl", "a, _ac+1");
    safeBranch("jnz", Ltrue, Lcont);
    emitLabel(Lcont);
    genExpr(rhs);
    emit("mov", "a, _ac");
    emit("orl", "a, _ac+1");
    safeBranch("jnz", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("mov", "a, #1");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emit("ljmp", Ldone);
    emitLabel(Lfalse);
    emit("mov", "a, #0");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emitLabel(Ldone);
}

void MCS51Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    emit("mov", "a, _ac");
    emit("orl", "a, _ac+1");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch("jz", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("mov", "a, #1");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emit("ljmp", Ldone);
    emitLabel(Lfalse);
    emit("mov", "a, #0");
    emit("mov", "_ac, a");
    emit("mov", "a, #0");
    emit("mov", "_ac+1, a");
    emitLabel(Ldone);
}

std::optional<std::string> MCS51Codegen::assembleInProcess(const std::string &asmText,
                                                             const std::string &format) const {
    if (format == "raw") return assembleMCS51(asmText);
    // Builds one format-neutral ObjectFile, then picks the requested
    // format's FileFormatWriter to serialize it.
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleMCS51Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> MCS51Codegen::debugMap(const std::string &asmText, const std::string &format,
        const std::string &sourcePath) const {
    (void)format;
    return assembleMCS51DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> MCS51Codegen::debugMapPreLink(const std::string &asmText,
                                                    const std::string &sourcePath) const {
    return assembleMCS51DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

// Only emits a marker when `debugMapEnabled_` (set via setDebugMapEnabled(),
// before generate() runs) and `line` actually differs from the last one
// emitted - see Pdp7Codegen.cpp's identical emitSourceLine(), which this
// mirrors exactly.
void MCS51Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
