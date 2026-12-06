#include "STM32Codegen.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <tuple>

#include "STM32Assembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Flash: holds the reset vector table and every instruction, nothing else - read-only on
// this board. `-kernel` loads the `--format=raw` output here.
constexpr uint32_t kFlashBase = 0x08000000;

// SRAM on this board (8KB, 0x20000000-0x20001FFF): every global lives here, reserved with
// `ram n`, never given image bytes; the stack grows down from its top.
constexpr uint32_t kRamBase = kSTM32RamBaseAddress;

// Top of SRAM - where sp starts, loaded by the Cortex-M reset exception from vector 0.
constexpr uint32_t kInitialSP = kSTM32RamBaseAddress + kSTM32RamSize;
}  // namespace

void STM32Codegen::loadImm(const std::string &reg, int64_t value) {
    auto v = static_cast<uint32_t>(value);
    emit("movw", cat(reg, ",", v & 0xFFFFu));
    if ((v >> 16) != 0) emit("movt", cat(reg, ",", v >> 16));
}

void STM32Codegen::loadAddr(const std::string &reg, const std::string &labelExpr) {
    emit("movw", cat(reg, ",", labelExpr));
    emit("movt", cat(reg, ",", labelExpr));
}

void STM32Codegen::adjustSp(int bytes) {
    if (bytes == 0) return;
    const char *op = bytes > 0 ? "add" : "sub";
    int mag = bytes > 0 ? bytes : -bytes;
    if (mag <= 4095) {
        emit(mag <= 508 ? op : (bytes > 0 ? "addw" : "subw"), cat("sp,sp,", mag));
        return;
    }
    loadImm("r3", mag);
    emit(op, "sp,sp,r3");
}

void STM32Codegen::declareTemp(const std::string &lbl, Type type) {
    ramTrailer_.push_back(lbl + ": ram " + std::to_string(widthOfType(type)));
}

void STM32Codegen::declareArray(const std::string &lbl, size_t count, Type elemType) {
    ramTrailer_.push_back(lbl + ": ram " + std::to_string(static_cast<size_t>(widthOfType(elemType)) * count));
}

// A literal element's value via loadImm(); a symbol element's address via the same loadAddr()
// genAddrOf() uses, with the thumb-bit adjustment (+1) when the element names a Function. The
// loaded value is copied into the RAM cell `lbl+offset` resolves to, truncated to `elemType`'s
// width; a `long long` literal also needs its high word written separately since `str` here is
// always exactly 4 bytes.
void STM32Codegen::genArrayElemInit(const std::string &lbl, size_t offset, Type elemType, const ir::ArrayInitElem &e) {
    if (!e.isSymbol && e.value == 0) return;  // the startup sequence already cleared SRAM
    int w = widthOfType(elemType);
    if (e.isSymbol) {
        loadAddr("r0", cat((e.slot ? label(e.slot) : label(e.func))));
        if (!e.slot) {
            loadImm("r1", 1);
            emit("adds", "r0,r0,r1");
        }
    } else if (w == 8) {
        auto v = static_cast<uint64_t>(e.value);
        loadImm("r0", static_cast<int32_t>(static_cast<uint32_t>(v)));
        loadImm("r1", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
    } else {
        loadImm("r0", static_cast<int32_t>(static_cast<uint32_t>(e.value)));
    }
    loadAddr("r2", cat(lbl, "+", offset));
    const char *store = w == 1 ? "strb" : w == 2 ? "strh" : "str";
    emit(store, "r0,[r2]");
    if (w == 8) {
        loadImm("r3", 4);
        emit("adds", "r2,r2,r3");
        emit("str", "r1,[r2]");
    }
}

// Flash-resident code that writes `value` into the RAM cell `lbl` resolves to, truncated to
// `type`'s width. The startup sequence clears all of SRAM first, so only a nonzero value needs
// a copy.
void STM32Codegen::genGlobalInit(const std::string &ramLabel, Type type, long value) {
    if (value == 0) return;
    int w = widthOfType(type);
    loadImm("r0", static_cast<int32_t>(static_cast<uint32_t>(value)));
    if (w == 8) loadImm("r1", static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(value) >> 32)));
    loadAddr("r2", cat(ramLabel));
    const char *store = w == 1 ? "strb" : w == 2 ? "strh" : "str";
    emit(store, "r0,[r2]");
    if (w == 8) {
        loadImm("r3", 4);
        emit("adds", "r2,r2,r3");
        emit("str", "r1,[r2]");
    }
}

// `byteOffsetFromFp` is already a byte displacement (IRBuilder.cpp accounts for the slot's
// width/alignment and, for a Param, the reservation past the saved r7/return address), so this
// just adds or subtracts it from r7 directly.
void STM32Codegen::loadFrameWordAddr(const std::string &reg, int byteOffsetFromFp) {
    emit("mov", cat(reg, ",r7"));
    if (byteOffsetFromFp == 0) return;
    loadImm("r3", (byteOffsetFromFp > 0 ? byteOffsetFromFp : -byteOffsetFromFp));
    emit((byteOffsetFromFp > 0 ? "adds" : "subs"), cat("", reg, ",", reg, ",r3"));
}

void STM32Codegen::loadFrameAddr(const std::string &reg, const ir::Slot *slot) {
    int byteOffsetFromFp =
        slot->kind == ir::SlotKind::Param ? slot->frameOffset : -ir::localLowOffset(*slot, typeWidths());
    loadFrameWordAddr(reg, byteOffsetFromFp);
}

void STM32Codegen::loadSlotAddr(const std::string &reg, const ir::Slot *slot) {
    if (slot->kind == ir::SlotKind::Global) {
        loadAddr(reg, cat(label(slot)));
    } else {
        loadFrameAddr(reg, slot);
    }
}

void STM32Codegen::loadArrayInitElem(const std::string &reg, const ir::ArrayInitElem &e) {
    if (!e.isSymbol) {
        loadImm(reg, static_cast<int32_t>(static_cast<uint32_t>(e.value)));
        return;
    }
    loadAddr(reg, cat((e.slot ? label(e.slot) : label(e.func))));
    if (!e.slot) {
        loadImm("r1", 1);
        emit("adds", cat(reg, ",", reg, ",r1"));
    }
}

std::string STM32Codegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    // In object mode, `prog` may not define `main`; no object file emits the vector
    // table/reset-handler/`_start` - STM32LinkerFactory.cpp synthesizes exactly one once every
    // object is merged. An object's flash section is `org 0` and its RAM section `ramorg 0`;
    // placing both is the linker's job, and it places each object's RAM at a word boundary.
    //
    // `ramOffset` is the running byte offset within RAM, used to pad ahead of a global wider
    // than 1 byte so every halfword and word access is naturally aligned.
    // --dump-asm wants one file per input, not one combined dump - see
    // AlphaCodegen.cpp's own generate() for the pattern this mirrors
    // (tellp()-position ranges, sliced into perFileAsm_ at the end).
    // `initRanges` are captured against `code_` before the swap below
    // (`initCode = code_.str(); code_.str("")`), so they stay valid
    // offsets into `initCode` afterward - the same bytes, just renamed.
    std::vector<std::tuple<std::string, size_t, size_t>> initRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> ramRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;

    size_t ramOffset = 0;
    std::string firstGlobal;
    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        // An external global is defined and reserves its RAM storage in another file; this
        // file only references it by name, deferred to a relocation.
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t ramStart = ramTrailer_.size();
        size_t initStart = static_cast<size_t>(code_.tellp());
        int align = std::min(widthOfType(slot->type), 4);
        size_t padding = (align - (ramOffset % align)) % align;
        if (padding > 0) {
            ramTrailer_.push_back("ram " + std::to_string(padding));
            ramOffset += padding;
        }
        const std::string lbl = label(slot.get());
        if (firstGlobal.empty()) firstGlobal = lbl;
        if (slot->arraySize > 0) {
            declareArray(lbl, static_cast<size_t>(slot->arraySize), slot->type);
            ramOffset += static_cast<size_t>(widthOfType(slot->type)) * static_cast<size_t>(slot->arraySize);
            // Each nonzero element is copied into RAM before `main` runs.
            int w = widthOfType(slot->type);
            for (size_t i = 0; i < slot->arrayInit.size(); i++) {
                genArrayElemInit(lbl, i * static_cast<size_t>(w), slot->type, slot->arrayInit[i]);
            }
        } else {
            declareTemp(lbl, slot->type);
            ramOffset += static_cast<size_t>(widthOfType(slot->type));
            genGlobalInit(lbl, slot->type, slot->hasInit ? slot->initValue : 0);
        }
        ramRanges.push_back({slot->sourceFile, ramStart, ramTrailer_.size()});
        initRanges.push_back({slot->sourceFile, initStart, static_cast<size_t>(code_.tellp())});
    }
    // Rounds this file's RAM up to a word, so whatever the linker places after it stays aligned.
    if (ramOffset % 4 != 0) ramTrailer_.push_back("ram " + std::to_string(4 - ramOffset % 4));
    std::string initCode = code_.str();
    code_.str("");

    emitRaw(cat("org ", (objectMode ? 0 : kFlashBase)));
    if (!objectMode) {
        if (!mainFn) err(0, "no 'main' function defined");
        emitRaw(cat("dw ", kInitialSP));  // vector[0]: initial sp
        emitRaw("dw _start+1");           // vector[1]: reset handler, with the Thumb bit set
        emitLabel("_start");
        emitStartupClear();
        emitVerbatim(initCode);
        emit("bl", label(mainFn));
        // main's result sits in r0 when execution reaches `halt`.
        emitLabel("halt");
        emit("b", "halt");
        emitRaw("");
    } else if (!initCode.empty()) {
        // Under separate compilation this object's global initializers run from its own
        // routine, which STM32LinkerFactory.cpp's entry sequence calls before `main`.
        emitLabel(kSTM32InitPrefix + firstGlobal);
        emitVerbatim(initCode);
        emit("bx", "lr");
        emitRaw("");
    }

    for (const auto &fb : prog.functionBodies) {
        size_t codeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, codeStart, static_cast<size_t>(code_.tellp())});
    }

    emitRaw("");
    emitRaw(cat("ramorg ", (objectMode ? 0 : kRamBase)));
    for (const auto &line : ramTrailer_) emitVerbatim(line);

    std::string codeStr = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);
    for (const auto &[file, s, e] : initRanges) perFileAsm_[file] += initCode.substr(s, e - s);
    for (const auto &[file, s, e] : ramRanges) {
        for (size_t i = s; i < e; i++) perFileAsm_[file] += ramTrailer_[i] + "\n";
    }

    return code_.str();
}

std::map<std::string, std::string> STM32Codegen::perFileAsm() const { return perFileAsm_; }

// SRAM is undefined at power-on, so the reset handler zeroes all of it (globals included) before
// any initializer runs. Nothing is on the stack yet, so clearing the stack area is harmless.
void STM32Codegen::emitStartupClear() {
    loadImm("r0", kRamBase);
    loadImm("r1", kInitialSP);
    emit("movs", "r2,0");
    emitLabel("__clear_ram");
    emit("str", "r2,[r0],4");
    emit("cmp", "r0,r1");
    emit("blo", "__clear_ram");
}

std::optional<std::string> STM32Codegen::debugMap(const std::string &asmText, const std::string &format,
                                                    const std::string &sourcePath) const {
    if (format != "raw") return std::nullopt;
    return assembleSTM32DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> STM32Codegen::debugMapPreLink(const std::string &asmText,
                                                    const std::string &sourcePath) const {
    return assembleSTM32DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

// Only emits a marker when `debugMapEnabled_` (set via setDebugMapEnabled(),
// before generate() runs) and `line` actually differs from the last one
// emitted - see Pdp7Codegen.cpp's identical emitSourceLine(), which this
// mirrors exactly.
void STM32Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

void STM32Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    emitLabel(label(fn.func));
    emit("push", "lr");
    emit("push", "r7");
    emit("mov", "r7,sp");
    // frameSize is a byte count, rounded up to whole words so sp stays word-aligned.
    frameSize_ = fn.func->frameSize;
    adjustSp(-((frameSize_ + 3) / 4) * 4);
    genStmt(*fn.body);
    emitEpilogue();  // only reached if control falls off the end with no `return`
    emitRaw("");
}

void STM32Codegen::emitEpilogue() {
    emit("mov", "sp,r7");
    emit("pop", "r7");
    emit("pop", "pc");
}

void STM32Codegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            if (isWide(s.cond->type)) emit("orrs", "r0,r1");
            emit("cmp", "r0,0");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("beq", (s.elseStmt ? Lelse : Ldone));
            genStmt(*s.thenStmt);
            if (s.elseStmt) {
                emit("b", Ldone);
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
            if (isWide(s.cond->type)) emit("orrs", "r0,r1");
            emit("cmp", "r0,0");
            emit("beq", Lend);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("b", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("b", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("b", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            // Early exit, so genFunction()'s fall-off-the-end epilogue never runs for this path.
            emitEpilogue();
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                loadFrameAddr("r2", s.declSlot);
                storeOperand("r2", s.declSlot->type);
            }
            // No "else" for a bare, uninitialized scalar: its frame word already exists
            // (genFunction()'s reserve-pushes made room for it), like an ordinary C automatic.
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            // `__asmline` lets the assembler report an error inside the block against its C
            // source line (the block's first text line is on s.line).
            emit("__asmline", s.line);
            emitVerbatim(s.asmText);
            if (!s.asmText.empty() && s.asmText.back() != '\n') emitRaw("");
            emit("__asmline", 0);
            return;
        }
        case ir::StmtKind::Label: {
            emitLabel(irLabel(s.labelId));
            return;
        }
        case ir::StmtKind::Goto: {
            emit("b", irLabel(s.labelId));
            return;
        }
    }
}

void STM32Codegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                auto v = static_cast<uint64_t>(e.intValue);
                loadImm("r0", static_cast<int32_t>(static_cast<uint32_t>(v)));
                loadImm("r1", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
                return;
            }
            loadImm("r0", static_cast<int32_t>(static_cast<uint32_t>(e.intValue)));
            return;
        }
        case ir::ExprKind::Var: {
            loadSlotAddr("r2", e.slot);
            loadOperand("r2", e.slot->type);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {  // slot[idx] = rhs
                genIndexAddr(e.slot, *e.lhs);  // r2 = target address
                emit("push", "r2");
                genExpr(*e.rhs);
                emit("pop", "r2");
                storeOperand("r2", e.slot->type);
                return;
            }
            genExpr(*e.rhs);
            loadSlotAddr("r2", e.slot);
            storeOperand("r2", e.slot->type);
            return;
        }
        case ir::ExprKind::DerefAssign: {
            // Stores at e.type's width/signedness: the pointee type of a typed pointer, or a
            // plain native int word for the untyped-int-as-address style.
            genExpr(*e.lhs);  // r0 = pointer value
            emit("mov", "r2,r0");
            emit("push", "r2");
            genExpr(*e.rhs);  // r0, or r1:r0 if wide
            emit("pop", "r2");
            storeOperand("r2", e.type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {  // slot[idx] op= rhs (including slot[idx]++/--)
                genIndexAddr(e.slot, *e.lhs);  // r2 = address
                genCompoundThroughR2(e);
                return;
            }
            // Plain scalar target - loadSlotAddr() is side-effect-free, so it's computed after
            // e.rhs, same order as the Assign case above.
            genExpr(*e.rhs);  // r0 = rhs
            emit("mov", "r1,r0");
            loadSlotAddr("r2", e.slot);
            loadOperand("r2", e.type);  // r0 = old
            if (e.yieldOld) emit("push", "r0");
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowR0To(e.type);
            storeOperand("r2", e.type);
            if (e.yieldOld) emit("pop", "r0");
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);  // r0 = pointer value
            emit("mov", "r2,r0");  // r2 = address
            genCompoundThroughR2(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            if (isWide(e.lhs->type)) emit("orrs", "r0,r1");
            emit("cmp", "r0,0");
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            emit("beq", Lelse);
            genExpr(*e.rhs);
            emit("b", Ldone);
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
                    emit("negs", "r0,r0");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                // Loads at e.type's width/signedness, as DerefAssign above.
                genExpr(*e.rhs);  // r0 = pointer value
                emit("mov", "r2,r0");
                loadOperand("r2", e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                emit("mvns", "r0,r0");
                if (isWide(e.rhs->type)) emit("mvns", "r1,r1");
            } else {  // "&"
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            // Arguments are pushed last-declared one first, matching Param addressing, and
            // released with `add sp` so a `long long` result in r0:r1 survives. A wide argument
            // pushes its high word first so its low word ends up closer to r7, matching a wide
            // Param's frameOffset/frameOffset+4 layout.
            int pushedWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("push", "r1");
                    emit("push", "r0");
                    pushedWords += 2;
                } else {
                    emit("push", "r0");
                    pushedWords += 1;
                }
            }
            emit("bl", label(e.func));
            adjustSp(4 * pushedWords);
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same stack-based argument convention as the Call case above - the callee's own
            // entry address is evaluated LAST, after every argument is already pushed, since
            // genExpr() uses r0/r1 as its own working registers and would otherwise clobber
            // it before the call. `blx r0` is an indirect call through whatever address r0
            // holds.
            int pushedWords = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                if (isWide(e.args[i]->type)) {
                    emit("push", "r1");
                    emit("push", "r0");
                    pushedWords += 2;
                } else {
                    emit("push", "r0");
                    pushedWords += 1;
                }
            }
            genExpr(*e.lhs);  // r0 = the callee's own entry address
            emit("blx", "r0");
            adjustSp(4 * pushedWords);
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            // Cortex-M has real PRIMASK/cpsie/cpsid, but nothing here sets up an
            // exception/interrupt table for it to matter against on a bare-metal no-OS compile.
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

// `r2` holds the computed address. `arraySize > 0` means the base is the array's first word
// (a label for a Global, or an r7-relative address for a Local/Param); otherwise `slot` is a
// pointer variable, so the base comes from reading that variable's stored value first. Either
// array's element addresses increase with the index.
void STM32Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);  // r0 = index
    // r0 *= the element type's width via a variable-count `lsl`, or a real multiply for a
    // non-power-of-two width (a struct's).
    int shift = elemShift(slot->type);
    if (shift > 0) {
        loadImm("r3", shift);
        emit("lsls", "r0,r0,r3");
    } else if (shift < 0) {
        scaleIndexByWidth(slot->type);
    }
    if (slot->arraySize > 0) {
        if (slot->kind == ir::SlotKind::Global) {
            loadAddr("r2", cat(label(slot)));
            emit("adds", "r2,r2,r0");
        } else {
            loadFrameAddr("r2", slot);
            emit("adds", "r2,r2,r0");
        }
        return;
    }
    loadSlotAddr("r2", slot);
    emit("ldr", "r2,[r2]");  // r2 = the pointer variable's own stored value
    emit("adds", "r2,r2,r0");
}

void STM32Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    loadOperand("r2", e.slot->type);
}

void STM32Codegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") { emit("adds", "r0,r0,r1"); return; }
    if (op == "-") { emit("subs", "r0,r0,r1"); return; }
    if (op == "*") { emit("muls", "r0,r1,r0"); return; }
    if (op == "&") { emit("ands", "r0,r1"); return; }
    if (op == "|") { emit("orrs", "r0,r1"); return; }
    if (op == "^") { emit("eors", "r0,r1"); return; }
    if (op == "<<" || op == ">>") {
        const char *insn = op == "<<" ? "lsls" : (isUnsigned ? "lsrs" : "asrs");
        emit(insn, "r0,r0,r1");
        return;
    }
    // "/" or "%": r4 = old / rhs (never r2, which must stay intact as the address register for
    // the store right after this call returns); "%" recovers the remainder via multiply-subtract.
    // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
    // *narrower* unsigned type promotes to plain signed `int` first, same as a signed one, so
    // the plain `isUnsigned` above (correct for `<<`/`>>`, which really does want the storage
    // type's own signedness) would wrongly force this unsigned too. See IRBuilder.cpp's own
    // buildCompoundRhs() for the matching half of this fix.
    emit(((type.isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned ? "udiv" : "sdiv"), "r4,r0,r1");
    if (op == "%") {
        emit("muls", "r4,r1,r4");     // r4 = r4 * r1 = quotient * rhs
        emit("subs", "r0,r0,r4");  // r0 = old - quotient*rhs = remainder
    } else {
        emit("mov", "r0,r4");
    }
}

// r2 must already hold the resolved address on entry; it's stashed on the stack across e.rhs's
// evaluation, since that can recursively reach arbitrary codegen (calls included) that may
// clobber every other register.
void STM32Codegen::genCompoundThroughR2(const ir::Expr &e) {
    emit("push", "r2");
    genExpr(*e.rhs);              // r0 = rhs
    emit("mov", "r1,r0");    // r1 = rhs, held across the r2 reload below
    emit("pop", "r2");        // r2 = address
    loadOperand("r2", e.type);         // r0 = old
    if (e.yieldOld) emit("push", "r0");
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));          // r0 = new (raw)
    narrowR0To(e.type);
    if (e.yieldOld) {
        emit("mov", "r4,r0");   // r4 = new
        emit("pop", "r0");       // r0 = old
        emit("mov", "r5,r0");     // r5 = old, preserved across the store below
        emit("mov", "r0,r4");      // r0 = new (storeOperand always stores from r0)
        storeOperand("r2", e.type);         // r2 still addresses the target (loadOperand never moves it - e.type is never wide)
        emit("mov", "r0,r5");          // r0 = old (final result)
    } else {
        storeOperand("r2", e.type);  // r0 already = new; r2 still addresses the target
    }
}

// Stores arrayInit into `slot`'s frame slots. Unlike a Global's static trailer, a Local's
// storage is a fresh frame region each call, so this must re-run every time. An element's
// address is i*widthOfType(slot->type) bytes above element 0's.
void STM32Codegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        loadArrayInitElem("r0", elem);
        if (w == 8 && !elem.isSymbol) {
            auto v = static_cast<uint64_t>(elem.value);
            loadImm("r1", static_cast<int32_t>(static_cast<uint32_t>(v >> 32)));
        }
        loadFrameWordAddr("r2", -ir::localLowOffset(*slot, typeWidths()) + w * static_cast<int>(i));
        storeOperand("r2", slot->type);
    }
}

void STM32Codegen::narrowR0To(Type to) {
    int w = widthOfType(to);
    if (w == 1) emit(to.isUnsigned ? "uxtb" : "sxtb", "r0,r0");
    if (w == 2) emit(to.isUnsigned ? "uxth" : "sxth", "r0,r0");
}

// `addrReg` holds the already-computed effective address (r2 by convention); loads into r0
// (or r0:r1 for `long long`), sign-extending (`ldrsb`/`ldrsh`) or zero-extending (`ldrb`/`ldrh`)
// a narrow value by its signedness.
void STM32Codegen::loadOperand(const std::string &addrReg, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit(type.isUnsigned ? "ldrb" : "ldrsb", cat("r0,[", addrReg, "]"));
    } else if (w == 2) {
        emit(type.isUnsigned ? "ldrh" : "ldrsh", cat("r0,[", addrReg, "]"));
    } else if (w == 4) {
        emit("ldr", cat("r0,[", addrReg, "]"));
    } else {
        emit("ldr", cat("r0,[", addrReg, "]"));
        loadImm("r3", 4);
        emit("adds", cat("r6,", addrReg, ",r3"));
        emit("ldr", "r1,[r6]");
    }
}

void STM32Codegen::storeOperand(const std::string &addrReg, Type type) {
    int w = widthOfType(type);
    if (w == 1) {
        emit("strb", cat("r0,[", addrReg, "]"));
    } else if (w == 2) {
        emit("strh", cat("r0,[", addrReg, "]"));
    } else if (w == 4) {
        emit("str", cat("r0,[", addrReg, "]"));
    } else {
        emit("str", cat("r0,[", addrReg, "]"));
        loadImm("r3", 4);
        emit("adds", cat("r6,", addrReg, ",r3"));
        emit("str", "r1,[r6]");
    }
}

// An implicit or explicit type conversion. IRBuilder already promotes narrower operands before
// Binary/Unary sees them, so the only work here is crossing the int/`long long` boundary or
// renarrowing via narrowR0To().
void STM32Codegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    genExpr(*e.lhs);
    if (fromWide && !toWide) {
        narrowR0To(to);  // r1 is simply discarded
    } else if (!fromWide && toWide) {
        if (from.isUnsigned) {
            loadImm("r1", 0);
        } else {
            emit("mov", "r1,r0");
            loadImm("r3", 31);
            emit("asrs", "r1,r1,r3");
        }
    } else if (!fromWide && !toWide) {
        narrowR0To(to);
    }
    // fromWide && toWide: the bit pattern is already correct, nothing
    // to do.
}

void STM32Codegen::genNegate64() {
    // Two's complement negate of r0:r1 in place.
    emit("mvns", "r0,r0");
    emit("mvns", "r1,r1");
    loadImm("r3", 1);
    emit("adds", "r0,r0,r3");
    loadImm("r3", 0);
    emit("adcs", "r1,r3");
}

void STM32Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        loadSlotAddr("r2", operand.slot);
        emit("mov", "r0,r2");
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        emit("mov", "r0,r2");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        // Cortex-M Thumb interworking: a function address must carry the Thumb-select bit
        // (LSB=1) for `blx` to branch into it correctly. Every function label is always even
        // (2-byte aligned), so this is exactly "address + 1".
        loadAddr("r0", cat(label(operand.func)));
        loadImm("r1", 1);
        emit("adds", "r0,r0,r1");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

// `long long` add/sub: evaluate lhs into r0:r1, stash it on the stack while rhs evaluates into
// r4:r5, then ripple the carry/borrow across the word pair with `adc`/`sbc`.
void STM32Codegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd) {
    genExpr(lhs);
    emit("push", "r1");
    emit("push", "r0");  // stack (top->bottom): lhs_lo, lhs_hi
    genExpr(rhs);
    emit("mov", "r4,r0");
    emit("mov", "r5,r1");  // r4=rhs_lo, r5=rhs_hi
    emit("pop", "r0");
    emit("pop", "r1");        // r0:r1 = lhs restored
    if (isAdd) {
        emit("adds", "r0,r0,r4");
        emit("adcs", "r1,r5");
    } else {
        emit("subs", "r0,r0,r4");
        emit("sbcs", "r1,r5");
    }
}

// 32x32->64 unsigned widening multiply: {r1:r0} = r6(a) * r4(b), both consumed. No widening
// multiply instruction exists, so this is a bit-serial shift-and-add loop: `a` consumed one
// bit at a time (shifted right, carry tested via `bhs`/`blo`); `b`'s doubled value (r4:r5,
// growing to 64 bits) added into the accumulator (r0:r1) whenever that bit is 1. Clobbers r0-r6.
void STM32Codegen::genMul64() {
    loadImm("r5", 0);  // r5 = b's high word (b, r4, is only ever 32 bits wide)
    loadImm("r0", 0);
    loadImm("r1", 0);
    loadImm("r2", 0);  // r2 = iteration count-up (0..32)
    std::string Lloop = newLabel(), LdoAdd = newLabel(), LskipAdd = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    loadImm("r3", 32);
    emit("cmp", "r2,r3");
    emit("beq", Ldone);
    loadImm("r3", 1);
    emit("adds", "r2,r2,r3");
    // The carry flag left by shifting out a's low bit IS that bit, tested via `bhs`/`blo`.
    emit("lsrs", "r6,r6,r3");
    emit("bhs", LdoAdd);
    emit("b", LskipAdd);
    emitLabel(LdoAdd);
    emit("adds", "r0,r0,r4");
    emit("adcs", "r1,r5");
    emitLabel(LskipAdd);
    // Double b (r4:r5) via self-add, carrying its old top bit into r5 through `adc`.
    emit("adds", "r4,r4,r4");
    emit("adcs", "r5,r5");
    emit("b", Lloop);
    emitLabel(Ldone);
}

// `long long` multiply, keeping the low 64 bits of the true 128-bit product: result =
// lo(lhs)*lo(rhs) (via genMul64()) plus the cross terms lhs_hi*rhs_lo/lhs_lo*rhs_hi folded into
// the high word only (truncating `mul` is exactly right for them).
void STM32Codegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("push", "r1");
    emit("push", "r0");  // stash lhs: top->bottom = lhs_lo, lhs_hi
    genExpr(rhs);
    emit("mov", "r6,r0");
    emit("mov", "r5,r1");  // r6=rhs_lo, r5=rhs_hi
    emit("pop", "r4");
    emit("pop", "r2");        // r4=lhs_lo, r2=lhs_hi
    // Cross terms computed now, before genMul64() clobbers r4/r6.
    emit("mov", "r3,r2");
    emit("muls", "r3,r6,r3");  // r3 = lhs_hi*rhs_lo
    emit("mov", "r2,r5");
    emit("muls", "r2,r4,r2");  // r2 = rhs_hi*lhs_lo
    emit("adds", "r2,r2,r3");
    emit("push", "r2");  // stash the cross-term sum across genMul64()'s own full clobber
    genMul64();                 // {r1:r0} = r6(rhs_lo) * r4(lhs_lo), the full 64-bit low*low product
    emit("pop", "r2");
    emit("adds", "r1,r1,r2");
}

// A `long long` shifted by a runtime count: no instruction here shifts more than 32 bits at
// once, so this is a counted loop of 1-bit shifts (r6 = count). `<<` doubles r0:r1 via the
// self-add carry-chained-doubling trick. `>>` has no `adc` analogue for the downward direction,
// so the bit crossing the r1/r0 boundary is captured into r4 before shifting, then OR'd into
// r0's new top bit via a precomputed 0x80000000 mask (r3); `isUnsigned` picks `asr` vs `lsr`
// for r1's shift.
void STM32Codegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("push", "r1");
    emit("push", "r0");
    genExpr(rhs);  // r0 = shift count (already promoted to a plain int)
    emit("mov", "r6,r0");
    emit("pop", "r0");
    emit("pop", "r1");  // r0:r1 restored = the value being shifted
    loadImm("r5", 1);            // r5 = the fixed amount (1) every shift/decrement below uses
    std::string Lloop = newLabel(), Ldone = newLabel();
    if (!isLeft) {
        loadImm("r3", 1);
        loadImm("r2", 31);
        emit("lsls", "r3,r3,r2");  // r3 = 0x80000000
    }
    emitLabel(Lloop);
    emit("cmp", "r6,0");
    emit("beq", Ldone);
    emit("subs", "r6,r6,r5");
    if (isLeft) {
        emit("adds", "r0,r0,r0");
        emit("adcs", "r1,r1");
    } else {
        std::string LskipOr = newLabel();
        emit("mov", "r4,r1");
        emit("ands", "r4,r5");  // r4 = r1's own old bit 0 (the bit crossing into r0)
        emit((isUnsigned ? "lsrs" : "asrs"), "r1,r1,r5");
        emit("lsrs", "r0,r0,r5");
        emit("cmp", "r4,0");
        emit("beq", LskipOr);
        emit("orrs", "r0,r3");
        emitLabel(LskipOr);
    }
    emit("b", Lloop);
    emitLabel(Ldone);
}

// Bit-serial shift/compare/subtract long division (no instruction here is wide enough for a
// genuine 64/64 divide): r0:r1 start as the dividend and finish as the quotient (restoring
// division, building the quotient into bits vacated as the dividend shifts left); r4:r5 is the
// remainder (starts 0); r2:r3 is the divisor. `isUnsigned` false divides magnitudes (each
// operand's sign bit, read before negating, is stashed and restored afterward per C's
// truncating-division rule).
void STM32Codegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("push", "r1");
    emit("push", "r0");
    genExpr(rhs);
    emit("mov", "r2,r0");
    emit("mov", "r3,r1");  // r2:r3 = divisor
    emit("pop", "r0");
    emit("pop", "r1");        // r0:r1 = dividend

    if (!isUnsigned) {
        loadImm("r4", 31);
        emit("mov", "r5,r1");
        emit("lsrs", "r5,r5,r4");  // r5 = dividend's own sign (0/1)
        emit("mov", "r6,r3");
        emit("lsrs", "r6,r6,r4");  // r6 = divisor's own sign (0/1)
        emit("push", "r5");
        emit("push", "r6");          // stack (top->bottom): dividendSign, divisorSign
        std::string LskipNegN = newLabel(), LskipNegD = newLabel();
        emit("cmp", "r5,0");
        emit("beq", LskipNegN);
        emit("mvns", "r0,r0");
        emit("mvns", "r1,r1");
        loadImm("r4", 1);
        emit("adds", "r0,r0,r4");
        loadImm("r4", 0);
        emit("adcs", "r1,r4");
        emitLabel(LskipNegN);
        emit("cmp", "r6,0");
        emit("beq", LskipNegD);
        emit("mvns", "r2,r2");
        emit("mvns", "r3,r3");
        loadImm("r4", 1);
        emit("adds", "r2,r2,r4");
        loadImm("r4", 0);
        emit("adcs", "r3,r4");
        emitLabel(LskipNegD);
    }

    loadImm("r4", 0);
    loadImm("r5", 0);  // remainder = 0
    loadImm("r6", 64);                 // iteration count-down (64..0), using `cmp rN,0`
                                                   // instead of a second compare register

    std::string Lloop = newLabel(), Ldone = newLabel();
    std::string LhiDiff = newLabel(), LsubYes = newLabel(), LsubNo = newLabel();
    emitLabel(Lloop);
    emit("cmp", "r6,0");
    emit("beq", Ldone);
    // No register is spare for a "1" constant - `push r3`/`pop r3` borrows the divisor's high
    // word as a scratch slot, safe since nothing reads it again until this restores it.
    emit("push", "r3");
    loadImm("r3", 1);
    emit("subs", "r6,r6,r3");
    emit("pop", "r3");

    // Shift {remainder:dividend} left by 1 as one combined value via carry-chained doubling;
    // the bit overflowing out of the dividend (r1's old top bit) lands in the remainder's new
    // bit 0 through the carry chain.
    emit("adds", "r0,r0,r0");
    emit("adcs", "r1,r1");
    emit("adcs", "r4,r4");
    emit("adcs", "r5,r5");

    // if (remainder >= divisor) { remainder -= divisor; quotient bit = 1 } - an unsigned
    // magnitude compare, since both operands were already negated non-negative for the signed case.
    emit("cmp", "r5,r3");
    emit("bne", LhiDiff);
    emit("cmp", "r4,r2");
    emit("bhs", LsubYes);
    emit("b", LsubNo);
    emitLabel(LhiDiff);
    emit("bhi", LsubYes);
    emit("b", LsubNo);
    emitLabel(LsubYes);
    emit("subs", "r4,r4,r2");
    emit("sbcs", "r5,r3");
    emit("push", "r3");
    loadImm("r3", 1);
    emit("adds", "r0,r0,r3");
    emit("pop", "r3");  // set the vacated quotient bit
    emitLabel(LsubNo);
    emit("b", Lloop);

    emitLabel(Ldone);
    if (!isUnsigned) {
        emit("pop", "r6");  // r6 = divisorSign
        emit("pop", "r2");  // r2 = dividendSign
        std::string LskipNegQ = newLabel(), LskipNegR = newLabel();
        emit("mov", "r3,r6");
        emit("eors", "r3,r2");  // r3 = divisorSign ^ dividendSign (quotient-negate flag)
        emit("cmp", "r3,0");
        emit("beq", LskipNegQ);
        emit("mvns", "r0,r0");
        emit("mvns", "r1,r1");
        loadImm("r6", 1);
        emit("adds", "r0,r0,r6");
        loadImm("r6", 0);
        emit("adcs", "r1,r6");
        emitLabel(LskipNegQ);
        emit("cmp", "r2,0");
        emit("beq", LskipNegR);
        emit("mvns", "r4,r4");
        emit("mvns", "r5,r5");
        loadImm("r6", 1);
        emit("adds", "r4,r4,r6");
        loadImm("r6", 0);
        emit("adcs", "r5,r6");
        emitLabel(LskipNegR);
    }
    if (wantRemainder) {
        emit("mov", "r0,r4");
        emit("mov", "r1,r5");
    }
}

// `long long` comparison: compare the high words first (per `isUnsigned`, since that's where
// the sign bit lives); only if equal does the low word matter, always compared unsigned.
void STM32Codegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    genExpr(lhs);
    emit("push", "r1");
    emit("push", "r0");
    genExpr(rhs);
    emit("mov", "r4,r0");
    emit("mov", "r5,r1");  // r4:r5 = rhs
    emit("pop", "r0");
    emit("pop", "r1");        // r0:r1 = lhs
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (op == "==" || op == "!=") {
        int onEqual = op == "==" ? 1 : 0;
        int onDiffer = op == "==" ? 0 : 1;
        emit("cmp", "r0,r4");
        emit("bne", Lfalse);
        emit("cmp", "r1,r5");
        emit("bne", Lfalse);
        loadImm("r0", onEqual);
        emit("b", Ldone);
        emitLabel(Lfalse);
        loadImm("r0", onDiffer);
        emitLabel(Ldone);
        return;
    }
    std::string signedCC = op == "<" ? "blt" : op == "<=" ? "ble" : op == ">" ? "bgt" : "bge";
    std::string unsignedCC = op == "<" ? "blo" : op == "<=" ? "bls" : op == ">" ? "bhi" : "bhs";
    std::string hiCC = isUnsigned ? unsignedCC : signedCC;
    std::string LhiDiff = newLabel();
    emit("cmp", "r1,r5");
    emit("bne", LhiDiff);
    emit("cmp", "r0,r4");
    emit(unsignedCC, cat("", Ltrue));
    emit("b", Lfalse);
    emitLabel(LhiDiff);
    emit(hiCC, cat("", Ltrue));
    emit("b", Lfalse);
    emitLabel(Lfalse);
    loadImm("r0", 0);
    emit("b", Ldone);
    emitLabel(Ltrue);
    loadImm("r0", 1);
    emitLabel(Ldone);
}

void STM32Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    // Arithmetic/bitwise/comparison operands already share one common type (IRBuilder's usual
    // arithmetic conversions), except shift (only the LHS's type matters) and &&/|| (handled
    // below, width-independent).
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAdd(*e.lhs, *e.rhs, op == "+");
            return;
        }
        genExpr(*e.lhs);
        emit("push", "r0");
        genExpr(*e.rhs);
        emit("pop", "r1");  // r1 = lhs, r0 = rhs
        if (op == "+") {
            emit("adds", "r0,r0,r1");  // r0 = rhs + lhs
        } else {
            emit("subs", "r0,r1,r0");  // r0 = lhs - rhs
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
        const char *insn = (op == "&") ? "ands" : (op == "|") ? "orrs" : "eors";
        if (wide) {
            genExpr(*e.lhs);
            emit("push", "r1");
            emit("push", "r0");
            genExpr(*e.rhs);
            emit("mov", "r4,r0");
            emit("mov", "r5,r1");
            emit("pop", "r0");
            emit("pop", "r1");  // r0:r1 = lhs
            emit(insn, "r0,r4");
            emit(insn, "r1,r5");
            return;
        }
        genExpr(*e.lhs);
        emit("push", "r0");
        genExpr(*e.rhs);
        emit("pop", "r1");  // r1 = lhs, r0 = rhs
        emit(insn, "r0,r1");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
            return;
        }
        genExpr(*e.lhs);
        emit("push", "r0");
        genExpr(*e.rhs);
        emit("mov", "r1,r0");  // r1 = shift count
        emit("pop", "r0");     // r0 = value to shift
        const char *insn = op == "<<" ? "lsls" : (isUnsigned ? "lsrs" : "asrs");
        emit(insn, "r0,r0,r1");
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

// Hardware multiply (`muls`): a genuine 32x32->32 product, no operand-width caveat.
void STM32Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("push", "r0");
    genExpr(rhs);
    emit("pop", "r1");    // r1 = lhs, r0 = rhs
    emit("muls", "r0,r1,r0");  // r0 = r0 * r1 = rhs * lhs
}

// Hardware divide (`sdiv`/`udiv`): a genuine signed/unsigned integer divide, so no software
// loop is needed; `%` is computed directly via one multiply-subtract.
void STM32Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("push", "r0");
    genExpr(rhs);
    emit("pop", "r1");          // r1 = lhs (dividend), r0 = rhs (divisor)
    emit((isUnsigned ? "udiv" : "sdiv"), "r2,r1,r0");  // r2 = lhs / rhs
    if (wantRemainder) {
        emit("muls", "r2,r0,r2");       // r2 = r2 * r0 = quotient * rhs
        emit("subs", "r0,r1,r2");    // r0 = lhs - quotient*rhs = remainder
    } else {
        emit("mov", "r0,r2");
    }
}

void STM32Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs) {
    if (isWide(lhs.type)) {
        genWideCompare(op, lhs, rhs, lhs.type.isUnsigned);
        return;
    }
    bool isUnsigned = lhs.type.isUnsigned;
    if (op == "==") return emitCompare(lhs, rhs, "beq", isUnsigned);
    if (op == "!=") return emitCompare(lhs, rhs, "bne", isUnsigned);
    if (op == "<") return emitCompare(lhs, rhs, isUnsigned ? "blo" : "blt", isUnsigned);
    if (op == "<=") return emitCompare(lhs, rhs, isUnsigned ? "bls" : "ble", isUnsigned);
    if (op == ">") return emitCompare(lhs, rhs, isUnsigned ? "bhi" : "bgt", isUnsigned);
    if (op == ">=") return emitCompare(lhs, rhs, isUnsigned ? "bhs" : "bge", isUnsigned);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

// `cmp` + condition-code branch: flags already encode signed/unsigned ordering correctly, no
// fixup needed. `isUnsigned` is unused here directly (baked into genCompare()'s choice of
// `branchIfTrue`) but documents why.
void STM32Codegen::emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &branchIfTrue,
                                 bool isUnsigned) {
    (void)isUnsigned;
    genExpr(lhs);
    emit("push", "r0");
    genExpr(rhs);
    emit("pop", "r1");  // r1 = lhs, r0 = rhs
    emit("cmp", "r1,r0");  // flags = r1 - r0 = lhs - rhs
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit(branchIfTrue, cat("", Ltrue));
    loadImm("r0", 0);
    emit("b", Ldone);
    emitLabel(Ltrue);
    loadImm("r0", 1);
    emitLabel(Ldone);
}

// A wide operand's truthiness needs both words: `orrs r0,r1` folds them before `cmp r0,0`.
void STM32Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("orrs", "r0,r1");
    std::string Lfalse = newLabel(), Ltrue = newLabel(), Ldone = newLabel();
    emit("cmp", "r0,0");
    emit("beq", Lfalse);
    genExpr(rhs);
    if (isWide(rhs.type)) emit("orrs", "r0,r1");
    emit("cmp", "r0,0");
    emit("beq", Lfalse);
    emit("b", Ltrue);
    emitLabel(Lfalse);
    loadImm("r0", 0);
    emit("b", Ldone);
    emitLabel(Ltrue);
    loadImm("r0", 1);
    emitLabel(Ldone);
}

void STM32Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    if (isWide(lhs.type)) emit("orrs", "r0,r1");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    emit("cmp", "r0,0");
    emit("bne", Ltrue);
    genExpr(rhs);
    if (isWide(rhs.type)) emit("orrs", "r0,r1");
    emit("cmp", "r0,0");
    emit("bne", Ltrue);
    emit("b", Lfalse);
    emitLabel(Ltrue);
    loadImm("r0", 1);
    emit("b", Ldone);
    emitLabel(Lfalse);
    loadImm("r0", 0);
    emitLabel(Ldone);
}

void STM32Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    if (isWide(rhs.type)) emit("orrs", "r0,r1");
    emit("cmp", "r0,0");
    std::string Ltrue = newLabel(), Ldone = newLabel();
    emit("beq", Ltrue);
    loadImm("r0", 0);
    emit("b", Ldone);
    emitLabel(Ltrue);
    loadImm("r0", 1);
    emitLabel(Ldone);
}

std::optional<std::string> STM32Codegen::assembleInProcess(const std::string &asmText,
                                                             const std::string &format) const {
    if (format == "raw") return assembleSTM32(asmText);
    // `coff`/`elf`/`macho`/`aout`/`objraw`: builds one format-neutral ObjectFile, then picks
    // that format's FileFormatWriter to serialize it.
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleSTM32Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

}  // namespace rcc
