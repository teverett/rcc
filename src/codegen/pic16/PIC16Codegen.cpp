#include "PIC16Codegen.h"

#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "PIC16Assembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

void emitInitByte(std::ostream &out, const std::string &lbl, uint8_t v) {
    if (v == 0) {
        out << "    clrf " << lbl << "\n";
    } else {
        out << "    movlw " << static_cast<int>(v) << "\n    movwf " << lbl << "\n";
    }
}

// `lbl`'s fixed address if it names one of the shared scratch
// pseudo-registers/software-stack cells, else std::nullopt.
std::optional<uint32_t> fixedRegAddr(const std::string &lbl) {
    if (lbl == "ac") return kPIC16RegAc;
    if (lbl == "bc") return kPIC16RegBc;
    if (lbl == "cx") return kPIC16RegCx;
    if (lbl == "dx") return kPIC16RegDx;
    if (lbl == "ptr") return kPIC16RegPtr;
    if (lbl == "SP") return kPIC16RegSP;
    if (lbl == "FP") return kPIC16RegFP;
    if (lbl == "SSTACK") return kPIC16RegSStack;
    return std::nullopt;
}
}  // namespace

void PIC16Codegen::declareRam(const std::string &lbl, int count) {
    if (objectMode_) {
        if (auto addr = fixedRegAddr(lbl)) {
            ramDecls_.push_back(lbl + " = " + std::to_string(*addr));
            return;
        }
    }
    ramDecls_.push_back(lbl + ": res " + std::to_string(count));
}

void PIC16Codegen::copy2(const std::string &dst, const std::string &src) {
    if (dst == src) return;
    emit("movf", cat(src, ",w"));
    emit("movwf", dst);
    emit("movf", cat(src, "+1,w"));
    emit("movwf", cat(dst, "+1"));
}

void PIC16Codegen::clear2(const std::string &lbl) {
    emit("clrf", lbl);
    emit("clrf", lbl + "+1");
}

void PIC16Codegen::shiftOneBit(const std::string &lbl, bool isLeft, bool arithmetic) {
    emit("bcf", "STATUS,0");
    if (arithmetic) {
        emit("btfsc", cat(lbl, "+1,7"));
        emit("bsf", "STATUS,0");
    }
    if (isLeft) {
        emit("rlf", cat(lbl, ",f"));
        emit("rlf", cat(lbl, "+1,f"));
    } else {
        emit("rrf", cat(lbl, "+1,f"));
        emit("rrf", cat(lbl, ",f"));
    }
}

// dst = a + b: low byte's ADDWF leaves its carry in STATUS<C>, folded into
// the high byte's operand (BTFSC + ADDLW 1) before the second ADDWF (no
// ADDWFC on this core). Safe when `dst` aliases `a`/`b`: the low-byte store
// happens before the high-byte read.
void PIC16Codegen::add16(const std::string &dst, const std::string &a, const std::string &b) {
    emit("movf", cat(b, ",w"));
    emit("addwf", cat(a, ",w"));
    emit("movwf", dst);
    emit("movf", cat(b, "+1,w"));
    emit("btfsc", "STATUS,0");
    emit("addlw", "1");
    emit("addwf", cat(a, "+1,w"));
    emit("movwf", cat(dst, "+1"));
}

// dst = a - b via SUBWF (f - W -> dest, subtrahend in W first). With
// `wantBorrow`, it also leaves STATUS<C> = 1 iff there was no borrow out
// of the whole 16-bit subtract (a >= b unsigned): when the low byte
// borrows (C=0), INCFSZ folds that borrow into the high byte's
// subtrahend; if that wraps b's high byte 0xFF to 0, the high byte is a's
// own and the borrow (C still 0) stands, so that case skips the second
// SUBWF rather than subtracting 0, which would report no borrow.
void PIC16Codegen::sub16(const std::string &dst, const std::string &a, const std::string &b, bool wantBorrow) {
    emit("movf", cat(b, ",w"));
    emit("subwf", cat(a, ",w"));
    emit("movwf", dst);
    emit("movf", cat(b, "+1,w"));
    if (!wantBorrow) {
        // ADDLW 1 folds the borrow in; its own wrap of 0xFF to 0 only
        // loses STATUS<C>, never the difference's bytes.
        emit("btfss", "STATUS,0");
        emit("addlw", "1");
        emit("subwf", cat(a, "+1,w"));
        emit("movwf", cat(dst, "+1"));
        return;
    }
    std::string Lsub = newLabel(), Ldone = newLabel();
    emit("btfss", "STATUS,0");
    emit("incfsz", cat(b, "+1,w"));
    emit("goto", Lsub);
    emit("movf", cat(a, "+1,w"));
    emit("movwf", cat(dst, "+1"));
    emit("goto", Ldone);
    emitLabel(Lsub);
    emit("subwf", cat(a, "+1,w"));
    emit("movwf", cat(dst, "+1"));
    emitLabel(Ldone);
}

// STATUS<C> = 1 iff a >= b (unsigned), without keeping the difference:
// the high bytes decide unless they're equal, then the low bytes do.
void PIC16Codegen::cmp16(const std::string &a, const std::string &b) {
    std::string Ldone = newLabel();
    emit("movf", cat(b, "+1,w"));
    emit("subwf", cat(a, "+1,w"));
    emit("btfss", "STATUS,2");
    emit("goto", Ldone);
    emit("movf", cat(b, ",w"));
    emit("subwf", cat(a, ",w"));
    emitLabel(Ldone);
}

// 16-bit increment via INCFSZ's "increment, skip next if result is zero":
// when the low byte wraps 0xFF->0x00, the following `goto` is skipped,
// falling into the high byte's INCF.
void PIC16Codegen::inc16(const std::string &lbl) {
    std::string Lskip = newLabel();
    emit("incfsz", cat(lbl, ",f"));
    emit("goto", Lskip);
    emit("incf", cat(lbl, "+1,f"));
    emitLabel(Lskip);
}

void PIC16Codegen::loadAcConst(uint16_t v) {
    emit("movlw", (v & 0xFF));
    emit("movwf", "ac");
    emit("movlw", ((v >> 8) & 0xFF));
    emit("movwf", "ac+1");
}

void PIC16Codegen::testAcZero() {
    emit("movf", "ac,w");
    emit("iorwf", "ac+1,w");
}

void PIC16Codegen::gotoIfZero(const std::string &target) {
    emit("btfsc", "STATUS,2");
    emit("goto", target);
}

void PIC16Codegen::gotoIfNonZero(const std::string &target) {
    emit("btfss", "STATUS,2");
    emit("goto", target);
}

void PIC16Codegen::storeAcIndirect(int width) {
    emit("movf", "ptr,w");
    emit("movwf", "FSR");
    emit("movf", "ac,w");
    emit("movwf", "INDF");
    if (width == 1) return;
    emit("incf", "FSR,f");
    emit("movf", "ac+1,w");
    emit("movwf", "INDF");
}

void PIC16Codegen::loadAcIndirect(int width, bool isUnsigned) {
    emit("movf", "ptr,w");
    emit("movwf", "FSR");
    emit("movf", "INDF,w");
    emit("movwf", "ac");
    if (width == 1) {
        signExtendAcHighByte(isUnsigned);
        return;
    }
    emit("incf", "FSR,f");
    emit("movf", "INDF,w");
    emit("movwf", "ac+1");
}

void PIC16Codegen::signExtendAcHighByte(bool isUnsigned) {
    if (isUnsigned) {
        emit("clrf", "ac+1");
        return;
    }
    // The branch on andlw's Z flag must come immediately after it.
    emit("movf", "ac,w");
    emit("andlw", "0x80");
    std::string Lneg = newLabel(), Ldone = newLabel();
    gotoIfNonZero(Lneg);
    emit("clrf", "ac+1");
    emit("goto", Ldone);
    emitLabel(Lneg);
    emit("movlw", "0xFF");
    emit("movwf", "ac+1");
    emitLabel(Ldone);
}

void PIC16Codegen::loadAcFromLabel(const std::string &lbl, int width, bool isUnsigned) {
    emit("movf", cat(lbl, ",w"));
    emit("movwf", "ac");
    if (width == 1) {
        signExtendAcHighByte(isUnsigned);
        return;
    }
    emit("movf", cat(lbl, "+1,w"));
    emit("movwf", "ac+1");
}

void PIC16Codegen::storeAcToLabel(const std::string &lbl, int width) {
    emit("movf", "ac,w");
    emit("movwf", lbl);
    if (width == 1) return;
    emit("movf", "ac+1,w");
    emit("movwf", cat(lbl, "+1"));
}

// Runtime push/pop on the shared `SSTACK` region via `SP`/FSR/INDF.
// Pushes low byte then high; pops high then low (LIFO). `SP` always
// points one past the current top of stack.
void PIC16Codegen::pushCell2(const std::string &src) {
    emit("movf", "SP,w");
    emit("movwf", "FSR");
    emit("movf", cat(src, ",w"));
    emit("movwf", "INDF");
    emit("incf", "FSR,f");
    emit("incf", "SP,f");
    emit("movf", cat(src, "+1,w"));
    emit("movwf", "INDF");
    emit("incf", "SP,f");
}

void PIC16Codegen::popCell2(const std::string &dst) {
    emit("decf", "SP,f");
    emit("movf", "SP,w");
    emit("movwf", "FSR");
    emit("movf", "INDF,w");
    emit("movwf", cat(dst, "+1"));
    emit("decf", "SP,f");
    emit("movf", "SP,w");
    emit("movwf", "FSR");
    emit("movf", "INDF,w");
    emit("movwf", dst);
}

void PIC16Codegen::pushPtrCell() {
    emit("movf", "SP,w");
    emit("movwf", "FSR");
    emit("movf", "ptr,w");
    emit("movwf", "INDF");
    emit("incf", "SP,f");
}

void PIC16Codegen::popPtrCell() {
    emit("decf", "SP,f");
    emit("movf", "SP,w");
    emit("movwf", "FSR");
    emit("movf", "INDF,w");
    emit("movwf", "ptr");
}

// A literal element's value is split into `width` compile-time-known bytes
// and loaded via emitInitByte(). A symbol element (dispatch-table
// address-of-function/global) is always native-int-width (2 bytes): a
// Function's program-memory word address splits low/high byte like
// genAddrOf()'s Func case (movlwcl/movlwch); a Slot's one-byte RAM address
// loads with a zero high byte, like genAddrOf()'s Var case.
void PIC16Codegen::emitInitElem(std::ostream &out, const std::string &base, int width, const ir::ArrayInitElem &e) {
    if (e.isSymbol) {
        const std::string hi = base + "+1";
        if (e.func) {
            out << "    movlwcl " << label(e.func) << "\n    movwf " << base << "\n";
            out << "    movlwch " << label(e.func) << "\n    movwf " << hi << "\n";
        } else {
            out << "    movlw " << label(e.slot) << "\n    movwf " << base << "\n";
            out << "    clrf " << hi << "\n";
        }
        for (int i = 2; i < width; i++) out << "    clrf " << base << "+" << i << "\n";
        return;
    }
    for (int i = 0; i < width; i++) {
        uint8_t b = static_cast<uint8_t>((static_cast<unsigned long>(e.value) >> (8 * i)) & 0xFF);
        emitInitByte(out, i == 0 ? base : base + "+" + std::to_string(i), b);
    }
}

std::string PIC16Codegen::generate(const ir::Program &prog, bool objectMode) {
    objectMode_ = objectMode;
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    // mainFn is only ever null in object mode, for a file that doesn't
    // define `main` itself.

    declareRam("ac", 2);
    declareRam("bc", 2);
    declareRam("cx", 2);
    declareRam("dx", 2);
    declareRam("ptr", 1);
    declareRam("SP", 1);
    // Holds the current call's frame base within `SSTACK`.
    declareRam("FP", 1);
    // A deeper program trips PIC16Assembler.cpp's "file-register space
    // exhausted" check rather than silently corrupting memory.
    declareRam("SSTACK", kPIC16SStackSize);

    // --dump-asm wants one file per input, not one combined dump - see
    // AlphaCodegen.cpp's own generate() for the pattern this mirrors
    // (tellp()-position ranges, sliced into perFileAsm_ at the end).
    // `globalInit`'s own content is tracked against itself, not wherever
    // it's later spliced to (`header`, or the object-mode init routine).
    std::vector<std::tuple<std::string, size_t, size_t>> initRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> ramRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;

    // Globals need real startup code, not a loaded data image: data
    // memory has no power-on value.
    std::ostringstream globalInit;
    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        // An external global isn't defined in this file; it's only ever
        // referenced by name, deferred to a data-space relocation.
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t ramStart = ramDecls_.size();
        size_t initStart = static_cast<size_t>(globalInit.tellp());
        const std::string lbl = label(slot.get());
        int elemWidth = widthOfType(slot->type);
        if (slot->arraySize > 0) {
            declareRam(lbl, slot->arraySize * elemWidth);
            for (size_t i = 0; i < slot->arrayInit.size(); i++) {
                std::string base = lbl + "+" + std::to_string(i * elemWidth);
                emitInitElem(globalInit, base, elemWidth, slot->arrayInit[i]);
            }
        } else {
            declareRam(lbl, elemWidth);
            long v = slot->hasInit ? slot->initValue : 0;
            for (int i = 0; i < elemWidth; i++) {
                uint8_t b = static_cast<uint8_t>((static_cast<unsigned long>(v) >> (8 * i)) & 0xFF);
                emitInitByte(globalInit, i == 0 ? lbl : lbl + "+" + std::to_string(i), b);
            }
        }
        ramRanges.push_back({slot->sourceFile, ramStart, ramDecls_.size()});
        initRanges.push_back({slot->sourceFile, initStart, static_cast<size_t>(globalInit.tellp())});
    }

    std::string firstGlobal;
    for (const auto &slot : prog.slots) {
        if (slot->kind == ir::SlotKind::Global && !slot->isExternal) {
            firstGlobal = label(slot.get());
            break;
        }
    }

    for (const auto &fb : prog.functionBodies) {
        size_t codeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, codeStart, static_cast<size_t>(code_.tellp())});
    }

    // In object mode each object's globals are written by its own init
    // routine, named after its first global (unique across objects, since
    // a global's own name is), which PIC16LinkerFactory.cpp's entry
    // sequence calls before `main`.
    if (objectMode && !firstGlobal.empty()) {
        emitLabel(kPIC16InitPrefix + firstGlobal);
        emitVerbatim(globalInit.str());
        emit("return");
    }

    std::string codeStr = code_.str();
    std::string initStr = globalInit.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);
    for (const auto &[file, s, e] : initRanges) perFileAsm_[file] += initStr.substr(s, e - s);
    for (const auto &[file, s, e] : ramRanges) {
        for (size_t i = s; i < e; i++) perFileAsm_[file] += ramDecls_[i] + "\n";
    }

    std::ostringstream header;
    header << "INDF = 0\nSTATUS = 3\nFSR = 4\nINTCON = 0x0B\n\n";
    // In object mode no object emits the entry sequence; the linker
    // synthesizes exactly one once every object is merged.
    header << "org 0\n";
    if (!objectMode) {
        header << "    goto START\n\n";
        header << "START:\n";
        header << "    movlw SSTACK\n    movwf SP\n";
        header << globalInit.str();
        header << "    call " << label(mainFn) << "\n";
        header << "HALT:\n    goto HALT\n\n";
    }

    std::ostringstream out;
    out << header.str();
    out << code_.str();
    // In whole-program mode every pseudo-register/global shares one `res`
    // counter starting at `kPIC16RamBase`. In object mode the fixed
    // pseudo-registers are already equates, so `ramDecls_` holds only
    // globals' `res` lines at the default `orgram` cursor (0).
    if (!objectMode) out << "\norgram " << kPIC16RamBase << "\n";
    for (const auto &l : ramDecls_) out << l << "\n";
    return out.str();
}

std::map<std::string, std::string> PIC16Codegen::perFileAsm() const { return perFileAsm_; }

std::optional<std::string> PIC16Codegen::debugMap(const std::string &asmText, const std::string &format,
                                                    const std::string &sourcePath) const {
    if (format != "hex") return std::nullopt;
    return assemblePIC16DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> PIC16Codegen::debugMapPreLink(const std::string &asmText,
                                                    const std::string &sourcePath) const {
    return assemblePIC16DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

// Only emits a marker when `debugMapEnabled_` (set via setDebugMapEnabled(),
// before generate() runs) and `line` actually differs from the last one
// emitted - see Pdp7Codegen.cpp's identical emitSourceLine(), which this
// mirrors exactly.
void PIC16Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

void PIC16Codegen::loadFrameBaseW(const ir::Slot *slot) {
    emit("movlw", frameSlotOffset(slot));
    emit("addwf", "FP,w");
}

void PIC16Codegen::loadFrameAddr(const ir::Slot *slot) {
    loadFrameBaseW(slot);
    emit("movwf", "ptr");
}

// Pushes the caller's `FP` onto `SSTACK` right after the argument words
// the caller already pushed, sets `FP` to this call's frame base
// (SP - 2*numParams), then reserves `frameSize` more words for Locals.
void PIC16Codegen::emitPrologue(int numParams, int frameSize) {
    emit("movlw", (2 * numParams));
    emit("subwf", "SP,w");
    emit("movwf", "ptr");  // ptr = this call's frame base (FP-to-be)
    emit("movf", "SP,w");
    emit("movwf", "FSR");
    emit("movf", "FP,w");
    emit("movwf", "INDF");  // save the caller's FP
    emit("incf", "SP,f");
    emit("movf", "ptr,w");
    emit("movwf", "FP");
    if (frameSize > 0) {
        emit("movlw", frameSize);
        emit("addwf", "SP,f");
    }
}

// Reverse of emitPrologue(): `SP = FP` deallocates the whole frame (Locals,
// saved-FP byte, argument words) at once, then restores the caller's FP
// (read before FP itself is overwritten).
void PIC16Codegen::emitEpilogue(int numParams) {
    emit("movlw", (2 * numParams));
    emit("addwf", "FP,w");
    emit("movwf", "FSR");
    emit("movf", "INDF,w");
    emit("movwf", "ptr");  // ptr = the caller's FP
    emit("movf", "FP,w");
    emit("movwf", "SP");
    emit("movf", "ptr,w");
    emit("movwf", "FP");
}

void PIC16Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    curNumParams_ = static_cast<int>(fn.func->params.size());
    emitLabel(label(fn.func));
    emitPrologue(curNumParams_, fn.func->frameSize);
    genStmt(*fn.body);
    emitEpilogue(curNumParams_);
    emit("return");
    emitRaw("");
}

void PIC16Codegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            testAcZero();
            std::string Lelse = s.elseStmt ? newLabel() : "";
            std::string Ldone = newLabel();
            gotoIfZero(s.elseStmt ? Lelse : Ldone);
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
            genExpr(*s.cond);
            testAcZero();
            gotoIfZero(Lend);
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
        case ir::StmtKind::Break: {
            emit("goto", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("goto", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            // Evaluated into `ac` before the epilogue runs; the epilogue's
            // scratch use of `ptr` never touches `ac`, so the return value
            // survives it intact.
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            emitEpilogue(curNumParams_);
            emit("return");
            return;
        }
        case ir::StmtKind::LocalDecl: {
            // The Local's frame words already exist (emitPrologue()
            // reserved them); this just fills them in.
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                loadFrameAddr(s.declSlot);
                storeAcIndirect(widthOfType(s.declSlot->type));
            }
            // An uninitialized scalar keeps whatever its frame slot held,
            // like an ordinary C automatic variable.
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            // `__asmline` lets PIC16Assembler.cpp report an error inside the block against its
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
            emit("goto", irLabel(s.labelId));
            return;
        }
    }
}

void PIC16Codegen::requireNarrow(const ir::Expr &e) const {
    if (widthOfType(e.type) > 2) {
        err(e.line, "'long'/'long long' arithmetic isn't supported on this target - "
                    "see PIC16Codegen.h's own header comment on requireNarrow()");
    }
}

// Narrowing to `char` masks off the high byte and, for a signed target,
// sign-extends bit 7 back across it; every other conversion is already a
// pure reinterpretation at this cell's fixed 2-byte width.
void PIC16Codegen::genConvert(const ir::Expr &e) {
    // A constant too big for `int` is typed `long`, but narrowing it only needs its low bytes, so
    // it's loaded directly instead of going through the (unsupported) wide path.
    if (e.lhs->kind == ir::ExprKind::IntLit && widthOfType(e.lhs->type) > 2) {
        loadAcConst(static_cast<uint16_t>(e.lhs->intValue));
    } else {
        genExpr(*e.lhs);
    }
    if (widthOfType(e.type) != 1) return;
    signExtendAcHighByte(e.type.isUnsigned);
}

void PIC16Codegen::genExpr(const ir::Expr &e) {
    requireNarrow(e);
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit:
            loadAcConst(static_cast<uint16_t>(e.intValue));
            return;
        case ir::ExprKind::Var: {
            // e.slot is always a scalar here; a bare array Var is rejected
            // outside of `&`.
            if (e.slot->kind == ir::SlotKind::Global) {
                loadAcFromLabel(label(e.slot), widthOfType(e.slot->type), e.slot->type.isUnsigned);
            } else {
                loadFrameAddr(e.slot);
                loadAcIndirect(widthOfType(e.slot->type), e.slot->type.isUnsigned);
            }
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {  // slot[idx] = rhs
                genIndexAddr(e.slot, *e.lhs);  // ptr = target address
                pushPtrCell();
                genExpr(*e.rhs);
                popPtrCell();
                storeAcIndirect(widthOfType(e.slot->type));
                return;
            }
            genExpr(*e.rhs);
            // Computing the target address never touches `ac`, so it's
            // safe to do after rhs is already evaluated into it.
            if (e.slot->kind == ir::SlotKind::Global) {
                storeAcToLabel(label(e.slot), widthOfType(e.slot->type));
            } else {
                loadFrameAddr(e.slot);
                storeAcIndirect(widthOfType(e.slot->type));
            }
            return;
        }
        case ir::ExprKind::DerefAssign: {
            genExpr(*e.lhs);  // ac = pointer value
            emit("movf", "ac,w");
            emit("movwf", "ptr");
            pushPtrCell();
            genExpr(*e.rhs);
            popPtrCell();
            storeAcIndirect(widthOfType(e.type));
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);  // ptr = target address
                genCompoundThroughPtr(e);
                return;
            }
            // Computing the target address never touches `ac`, so it's
            // simply recomputed (or named again) after rhs.
            genExpr(*e.rhs);  // ac = rhs
            copy2("dx", "ac");  // dx = rhs, held until consumed
            if (e.slot->kind == ir::SlotKind::Global) {
                loadAcFromLabel(label(e.slot), widthOfType(e.slot->type), e.slot->type.isUnsigned);  // ac = old
            } else {
                loadFrameAddr(e.slot);
                loadAcIndirect(widthOfType(e.slot->type), e.slot->type.isUnsigned);  // ac = old
            }
            copy2("bc", "ac");  // bc = old - genCompoundOp()'s precondition
            if (e.yieldOld) pushCell2("bc");  // old, saved across genCompoundOp()
            copy2("ac", "dx");  // ac = rhs - genCompoundOp()'s other precondition
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowAcTo(e.type);
            if (e.slot->kind == ir::SlotKind::Global) {
                storeAcToLabel(label(e.slot), widthOfType(e.slot->type));
            } else {
                loadFrameAddr(e.slot);
                storeAcIndirect(widthOfType(e.slot->type));
            }
            if (e.yieldOld) popCell2("ac");  // ac = old (final result)
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);  // ac = pointer value
            emit("movf", "ac,w");
            emit("movwf", "ptr");
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testAcZero();
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            gotoIfZero(Lelse);
            genExpr(*e.rhs);
            emit("goto", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::Unary: {
            if (e.op == "-") {
                genExpr(*e.rhs);
                emit("comf", "ac,f");
                emit("comf", "ac+1,f");
                inc16("ac");
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);  // ac = pointer value
                emit("movf", "ac,w");
                emit("movwf", "ptr");
                loadAcIndirect(widthOfType(e.type), e.type.isUnsigned);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("comf", "ac,f");
                emit("comf", "ac+1,f");
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            // Each argument is pushed onto `SSTACK` in paramIndex order
            // (SP only increments, so the first pushed argument ends up
            // at the lowest address), the layout emitPrologue() expects.
            for (size_t i = 0; i < e.args.size(); i++) {
                genExpr(*e.args[i]);
                pushCell2("ac");
            }
            emit("call", label(e.func));
            return;
        }
        case ir::ExprKind::CallPtr: {
            // CALL/GOTO only take an inline literal target; the core's one
            // computed jump (writing PCL, with PCLATH supplying the high
            // bits) isn't used, so a function pointer can be stored,
            // compared, or passed around, but not called through.
            err(e.line, "calling through a function pointer isn't supported on this target - "
                        "CALL/GOTO only take a literal address, and rcc doesn't generate a computed jump through PCL");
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
            // Global-interrupt enable/disable: INTCON<7> (GIE). No
            // peripheral interrupt source is ever enabled, so this alone
            // is inert but real.
            emit((e.op == "ion" ? "bsf" : "bcf"), "INTCON,7");
            return;
        }
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

// Leaves slot[idxExpr]'s effective file address in `ptr` (one byte).
// `idxExpr` is evaluated first and alone, since it may itself clobber
// every pseudo-register this function uses.
void PIC16Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);  // ac = index
    scaleAc(widthOfType(slot->type));
    if (slot->kind == ir::SlotKind::Global) {
        std::string lbl = label(slot);
        if (slot->arraySize > 0) {
            emit("movlw", lbl);
        } else {
            emit("movf", cat(lbl, ",w"));
        }
    } else if (slot->arraySize > 0) {
        // A Local/Param array's base is FP-relative.
        loadFrameBaseW(slot);
    } else {
        // A Local/Param pointer variable's value is the base to index
        // from, read out of its frame slot first.
        loadFrameAddr(slot);
        emit("movf", "ptr,w");
        emit("movwf", "FSR");
        emit("movf", "INDF,w");
    }
    emit("addwf", "ac,w");
    emit("movwf", "ptr");
}

// ac *= width, a compile-time constant: a power of two is that many
// shifts; any other width (a 3-byte struct, say) adds `index << bit` into
// the product for each bit set in it, using `cx` for the shifted index.
void PIC16Codegen::scaleAc(int width) {
    if ((width & (width - 1)) == 0) {
        for (int w = width; w > 1; w >>= 1) shiftOneBit("ac", /*isLeft=*/true);
        return;
    }
    copy2("cx", "ac");
    clear2("ac");
    for (int bit = 0; (width >> bit) != 0; bit++) {
        if (bit > 0) shiftOneBit("cx", /*isLeft=*/true);
        if ((width >> bit) & 1) add16("ac", "ac", "cx");
    }
}

void PIC16Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadAcIndirect(widthOfType(e.slot->type), e.slot->type.isUnsigned);
}

void PIC16Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        if (operand.slot->kind == ir::SlotKind::Global) {
            emit("movlw", label(operand.slot));
            emit("movwf", "ac");
        } else {
            loadFrameAddr(operand.slot);
            emit("movf", "ptr,w");
            emit("movwf", "ac");
        }
        emit("clrf", "ac+1");
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("movf", "ptr,w");
        emit("movwf", "ac");
        emit("clrf", "ac+1");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        // `ac` holds fn's program-memory word address, split low/high
        // byte. It can be stored, compared, or passed around, but not
        // called through (see the CallPtr case in genExpr()).
        emit("movlwcl", label(operand.func));
        emit("movwf", "ac");
        emit("movlwch", label(operand.func));
        emit("movwf", "ac+1");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

// Stores arrayInit into `slot`'s frame words; re-run on every call since
// a Local's storage is a fresh frame region each activation, unlike a
// Global's static trailer. arrayInit is always zero-padded to arraySize.
// A symbol element is a Function's program-memory address (movlwcl/
// movlwch) or another Slot's address - compile-time for a Global, FP-
// relative for a Local/Param. Element `i`'s address is the slot's base
// plus `i` element-widths (increasing, since SSTACK grows upward). A
// literal element is written byte by byte directly, bypassing `ac`, so a
// local array wider than `ac` (long/long long) can still be initialized.
void PIC16Codegen::genLocalArrayInit(const ir::Slot *slot) {
    int elemWidth = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        int addrOffset = frameSlotOffset(slot) + elemWidth * static_cast<int>(i);
        if (elem.isSymbol) {
            if (elem.func) {
                emit("movlwcl", label(elem.func));
                emit("movwf", "ac");
                emit("movlwch", label(elem.func));
                emit("movwf", "ac+1");
            } else if (elem.slot->kind == ir::SlotKind::Global) {
                emit("movlw", label(elem.slot));
                emit("movwf", "ac");
                emit("clrf", "ac+1");
            } else {
                loadFrameAddr(elem.slot);
                emit("movf", "ptr,w");
                emit("movwf", "ac");
                emit("clrf", "ac+1");
            }
            emit("movlw", addrOffset);
            emit("addwf", "FP,w");
            emit("movwf", "ptr");
            storeAcIndirect(2);
            continue;
        }
        for (int b = 0; b < elemWidth; b++) {
            uint8_t byteVal = static_cast<uint8_t>((static_cast<unsigned long>(elem.value) >> (8 * b)) & 0xFF);
            emit("movlw", (addrOffset + b));
            emit("addwf", "FP,w");
            emit("movwf", "ptr");
            emit("movf", "ptr,w");
            emit("movwf", "FSR");
            if (byteVal == 0) {
                emit("clrf", "INDF");
            } else {
                emit("movlw", static_cast<int>(byteVal));
                emit("movwf", "INDF");
            }
        }
    }
}

// Every binary op saves its left operand across evaluating the right one
// on `SSTACK` (a fixed cell would be clobbered by a nested call).
void PIC16Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    if (op == "+" || op == "-") {
        genExpr(*e.lhs);
        pushCell2("ac");
        genExpr(*e.rhs);
        popCell2("bc");
        if (op == "+") {
            add16("ac", "bc", "ac");
        } else {
            sub16("ac", "bc", "ac");
        }
        return;
    }
    if (op == "*") {
        genMul(*e.lhs, *e.rhs);
        return;
    }
    if (op == "/") {
        genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/false);
        return;
    }
    if (op == "%") {
        genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/true);
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        genExpr(*e.lhs);
        pushCell2("ac");
        genExpr(*e.rhs);
        popCell2("bc");
        const char *insn = (op == "&") ? "andwf" : (op == "|") ? "iorwf" : "xorwf";
        emit("movf", "bc,w");
        emit(insn, "ac,w");
        emit("movwf", "ac");
        emit("movf", "bc+1,w");
        emit(insn, "ac+1,w");
        emit("movwf", "ac+1");
        return;
    }
    if (op == "<<" || op == ">>") {
        genShift(*e.lhs, *e.rhs, op == "<<", isUnsignedInt(e.lhs->type));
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

// No variable-count shift instruction (RLF/RRF rotate exactly one bit),
// so loop `rhs` times via shiftOneBit(). A signed right shift copies the
// sign bit in.
void PIC16Codegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    pushCell2("ac");
    genExpr(rhs);
    emit("movf", "ac,w");
    emit("movwf", "cx");  // cx = shift count (low byte only)
    popCell2("ac");  // ac = value to shift
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("movf", "cx,w");  // MOVF also sets Z
    emit("btfsc", "STATUS,2");
    emit("goto", Ldone);
    shiftOneBit("ac", isLeft, /*arithmetic=*/!isLeft && !isUnsigned);
    emit("decf", "cx,f");
    emit("goto", Lloop);
    emitLabel(Ldone);
}

// Textbook shift-and-add multiply (no hardware multiply): `bc` is the
// multiplicand (doubled each iteration), `dx` the multiplier (halved
// each iteration, consumed one bit at a time), `ac` the accumulating
// product.
void PIC16Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    pushCell2("ac");
    genExpr(rhs);
    copy2("dx", "ac");  // dx = multiplier
    popCell2("bc");     // bc = multiplicand
    clear2("ac");
    emit("movlw", "16");
    emit("movwf", "cx");
    std::string Lloop = newLabel(), Ldone = newLabel(), Lskipadd = newLabel();
    emitLabel(Lloop);
    emit("movf", "cx,w");
    emit("btfsc", "STATUS,2");
    emit("goto", Ldone);
    emit("movf", "dx,w");
    emit("andlw", "1");
    emit("btfsc", "STATUS,2");
    emit("goto", Lskipadd);
    add16("ac", "ac", "bc");
    emitLabel(Lskipadd);
    shiftOneBit("bc", /*isLeft=*/true);
    shiftOneBit("dx", /*isLeft=*/false);
    emit("decf", "cx,f");
    emit("goto", Lloop);
    emitLabel(Ldone);
}

// No hardware divide: genDivModCore() does the division, once both
// operands are in place.
void PIC16Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder) {
    bool isUnsigned = isUnsignedInt(lhs.type) || isUnsignedInt(rhs.type);
    genExpr(lhs);
    pushCell2("ac");
    genExpr(rhs);
    copy2("bc", "ac");  // bc = divisor
    popCell2("dx");     // dx = dividend
    genDivModCore(wantRemainder, isUnsigned);
}

void PIC16Codegen::neg16(const std::string &lbl) {
    emit("comf", cat(lbl, ",f"));
    emit("comf", cat(lbl, "+1,f"));
    inc16(lbl);
}

// dx / bc, leaving the quotient or remainder in `ac`. 16-step shift-and-
// subtract long division: each step shifts the next dividend bit (from
// `dx`'s top) into the remainder `cx`, and subtracts `bc` from it when it
// fits, shifting a 1 quotient bit into `dx`'s bottom. A remainder bit
// shifted out of `cx`'s top means the remainder is already larger than any
// 16-bit divisor, so that step always subtracts. FSR counts the steps
// (nothing else uses it until the loop ends).
//
// A signed division divides the magnitudes, then negates the quotient when
// the operand signs differ and the remainder when the dividend is negative
// (C's truncation toward zero). Those two flags are kept on `SSTACK` across
// the loop. Division by zero gives quotient 0xFFFF and remainder = dividend.
void PIC16Codegen::genDivModCore(bool wantRemainder, bool isUnsigned) {
    std::string Lneg = newLabel();
    if (!isUnsigned) {
        std::string Ldiv = newLabel();
        emit("clrf", "ac");
        emit("btfss", "dx+1,7");
        emit("goto", Lneg);
        emit("movlw", "3");  // bit 0: negate the remainder, bit 1: negate the quotient
        emit("movwf", "ac");
        neg16("dx");
        emitLabel(Lneg);
        emit("btfss", "bc+1,7");
        emit("goto", Ldiv);
        emit("movlw", "2");
        emit("xorwf", "ac,f");
        neg16("bc");
        emitLabel(Ldiv);
        pushCell2("ac");
    }
    std::string Lloop = newLabel(), Lforce = newLabel(), Ltake = newLabel(), Lskip = newLabel();
    clear2("cx");
    emit("movlw", "16");
    emit("movwf", "FSR");
    emitLabel(Lloop);
    emit("bcf", "STATUS,0");
    emit("rlf", "dx,f");
    emit("rlf", "dx+1,f");
    emit("rlf", "cx,f");
    emit("rlf", "cx+1,f");
    emit("btfsc", "STATUS,0");
    emit("goto", Lforce);
    sub16("ac", "cx", "bc", /*wantBorrow=*/true);  // STATUS<C> = 1 iff no borrow (cx >= bc)
    emit("btfss", "STATUS,0");
    emit("goto", Lskip);
    emit("goto", Ltake);
    emitLabel(Lforce);
    sub16("ac", "cx", "bc");
    emitLabel(Ltake);
    copy2("cx", "ac");
    emit("bsf", "dx,0");
    emitLabel(Lskip);
    emit("decfsz", "FSR,f");
    emit("goto", Lloop);
    if (!isUnsigned) {
        std::string Lq = newLabel(), Lr = newLabel();
        popCell2("ac");
        emit("btfss", "ac,1");
        emit("goto", Lq);
        neg16("dx");
        emitLabel(Lq);
        emit("btfss", "ac,0");
        emit("goto", Lr);
        neg16("cx");
        emitLabel(Lr);
    }
    copy2("ac", wantRemainder ? "cx" : "dx");
}

// Precondition: `bc` holds `old`, `ac` holds `rhs` - the same register
// roles genBinary()'s operator bodies settle into after evaluating their
// own lhs/rhs. Leaves the raw new value in `ac`.
// `x op= y` divides unsigned when `y` is `unsigned int`, even though the
// IR has already converted `y` to `x`'s type.
bool PIC16Codegen::compoundRhsUnsigned(const ir::Expr &e) const {
    return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && isUnsignedInt(e.rhs->lhs->type);
}

void PIC16Codegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    if (op == "+") {
        add16("ac", "bc", "ac");
        return;
    }
    if (op == "-") {
        sub16("ac", "bc", "ac");
        return;
    }
    if (op == "*") {
        copy2("dx", "ac");  // dx = multiplier (rhs) - bc already holds the multiplicand (old)
        clear2("ac");
        emit("movlw", "16");
        emit("movwf", "cx");
        std::string Lloop = newLabel(), Ldone = newLabel(), Lskipadd = newLabel();
        emitLabel(Lloop);
        emit("movf", "cx,w");
        emit("btfsc", "STATUS,2");
        emit("goto", Ldone);
        emit("movf", "dx,w");
        emit("andlw", "1");
        emit("btfsc", "STATUS,2");
        emit("goto", Lskipadd);
        add16("ac", "ac", "bc");
        emitLabel(Lskipadd);
        shiftOneBit("bc", /*isLeft=*/true);
        shiftOneBit("dx", /*isLeft=*/false);
        emit("decf", "cx,f");
        emit("goto", Lloop);
        emitLabel(Ldone);
        return;
    }
    if (op == "/" || op == "%") {
        copy2("dx", "bc");  // dx = dividend (old) - copied before bc is overwritten below
        copy2("bc", "ac");   // bc = divisor (rhs)
        genDivModCore(op == "%", isUnsignedInt(type) || rhsUnsigned);
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = (op == "&") ? "andwf" : (op == "|") ? "iorwf" : "xorwf";
        emit("movf", "bc,w");
        emit(insn, "ac,w");
        emit("movwf", "ac");
        emit("movf", "bc+1,w");
        emit(insn, "ac+1,w");
        emit("movwf", "ac+1");
        return;
    }
    // "<<" or ">>"
    emit("movf", "ac,w");
    emit("movwf", "cx");  // cx = shift count (rhs's own low byte)
    copy2("ac", "bc");                           // ac = value to shift (old)
    std::string Lloop = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("movf", "cx,w");
    emit("btfsc", "STATUS,2");
    emit("goto", Ldone);
    shiftOneBit("ac", op == "<<", /*arithmetic=*/op == ">>" && !isUnsignedInt(type));
    emit("decf", "cx,f");
    emit("goto", Lloop);
    emitLabel(Ldone);
}

// `ptr` holds the resolved address on entry, stashed via pushPtrCell()
// while `rhs` (which may itself clobber every pseudo-register) is
// evaluated. `yieldOld`'s value survives on `SSTACK` across
// genCompoundOp()'s use of bc/cx/dx.
void PIC16Codegen::genCompoundThroughPtr(const ir::Expr &e) {
    pushPtrCell();        // stash address
    genExpr(*e.rhs);        // ac = rhs
    copy2("dx", "ac");         // dx = rhs, held until genCompoundOp() consumes it
    popPtrCell();                // ptr = address, restored only now
    loadAcIndirect(widthOfType(e.type), e.type.isUnsigned);  // ac = old
    copy2("bc", "ac");                                         // bc = old - genCompoundOp()'s precondition
    if (e.yieldOld) pushCell2("bc");  // old, saved across genCompoundOp()
    copy2("ac", "dx");                  // ac = rhs - genCompoundOp()'s other precondition
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));          // ac = new (raw)
    narrowAcTo(e.type);
    storeAcIndirect(widthOfType(e.type));  // ptr still untouched since popPtrCell()
    if (e.yieldOld) popCell2("ac");          // ac = old (final result)
}

void PIC16Codegen::narrowAcTo(Type to) {
    if (widthOfType(to) != 1) return;
    signExtendAcHighByte(to.isUnsigned);
}

void PIC16Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    if (op == "==") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/true);
    if (op == "!=") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/false);
    if (op == "<") return emitLessCompare(lhs, rhs, /*invert=*/false);
    if (op == ">") return emitLessCompare(rhs, lhs, /*invert=*/false);
    if (op == "<=") return emitLessCompare(rhs, lhs, /*invert=*/true);
    if (op == ">=") return emitLessCompare(lhs, rhs, /*invert=*/true);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// `==`/`!=` need no sign handling: sub16() is zero iff the operands are
// equal, checked by ORing both result bytes.
void PIC16Codegen::emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual) {
    genExpr(lhs);
    pushCell2("ac");
    genExpr(rhs);
    popCell2("bc");  // bc = lhs, ac = rhs
    sub16("cx", "bc", "ac");
    emit("movf", "cx,w");
    emit("iorwf", "cx+1,w");
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit((wantEqual ? "btfsc" : "btfss"), "STATUS,2");
    emit("goto", Ltrue);
    clear2("ac");
    emit("goto", Ldone);
    emitLabel(Ltrue);
    emit("movlw", "1");
    emit("movwf", "ac");
    emit("clrf", "ac+1");
    emitLabel(Ldone);
}

// 16-bit "a < b" from cmp16()'s STATUS<C>, an unsigned comparison. A
// signed one first flips the top bit of each operand's high byte (the
// sign-bit-bias trick), which maps signed order onto unsigned order.
void PIC16Codegen::emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert) {
    bool isUnsigned = isUnsignedInt(a.type) || isUnsignedInt(b.type);
    genExpr(a);
    pushCell2("ac");
    genExpr(b);
    popCell2("bc");  // bc = a, ac = b
    if (!isUnsigned) {
        emit("movf", "bc+1,w");
        emit("xorlw", "0x80");
        emit("movwf", "bc+1");
        emit("movf", "ac+1,w");
        emit("xorlw", "0x80");
        emit("movwf", "ac+1");
    }
    cmp16("bc", "ac");  // STATUS<C> = 0 iff a < b (biased)
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit((invert ? "btfsc" : "btfss"), "STATUS,0");
    emit("goto", Ltrue);
    clear2("ac");
    emit("goto", Ldone);
    emitLabel(Ltrue);
    emit("movlw", "1");
    emit("movwf", "ac");
    emit("clrf", "ac+1");
    emitLabel(Ldone);
}

void PIC16Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testAcZero();
    gotoIfZero(Lfalse);
    genExpr(rhs);
    testAcZero();
    gotoIfZero(Lfalse);
    emitLabel(Ltrue);
    emit("movlw", "1");
    emit("movwf", "ac");
    emit("clrf", "ac+1");
    emit("goto", Ldone);
    emitLabel(Lfalse);
    clear2("ac");
    emitLabel(Ldone);
}

void PIC16Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testAcZero();
    gotoIfNonZero(Ltrue);
    genExpr(rhs);
    testAcZero();
    gotoIfNonZero(Ltrue);
    emitLabel(Lfalse);
    clear2("ac");
    emit("goto", Ldone);
    emitLabel(Ltrue);
    emit("movlw", "1");
    emit("movwf", "ac");
    emit("clrf", "ac+1");
    emitLabel(Ldone);
}

void PIC16Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testAcZero();
    std::string Ltrue = newLabel(), Ldone = newLabel();
    gotoIfZero(Ltrue);
    clear2("ac");
    emit("goto", Ldone);
    emitLabel(Ltrue);
    emit("movlw", "1");
    emit("movwf", "ac");
    emit("clrf", "ac+1");
    emitLabel(Ldone);
}

std::optional<std::string> PIC16Codegen::assembleInProcess(const std::string &asmText,
                                                             const std::string &format) const {
    if (format == "hex") return assemblePIC16(asmText);
    // coff/elf/aout/objraw: build one format-neutral ObjectFile, then pick
    // that format's FileFormatWriter to serialize it.
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assemblePIC16Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

}  // namespace rcc
