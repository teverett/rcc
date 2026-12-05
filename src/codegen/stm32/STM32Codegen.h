#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates ARMv7-M Thumb-2 assembly in UAL (see STM32Assembler.h and ArmMAssembler.h) for a
// real STM32 Cortex-M3.
//
// `int` is 32 bits, the native register width. Live values use four registers: r0 (genExpr()'s
// result), r1 (the other operand of a binary op), r2 (a computed address), r3 (scratch for a
// frame-relative offset, see loadFrameWordAddr()); the `long long` helpers also use r4-r6. r7 is
// the dedicated frame pointer (see genFunction()), never used otherwise. The hardware stack saves
// one operand across evaluating the other and passes call arguments; calls use real
// `bl`/`push lr`+`pop pc` linkage. Constants and addresses are loaded with `movw`/`movt`, which
// leave the flags alone, so a constant load can sit between a flag-setting instruction and the
// conditional branch or `adcs`/`sbcs` that reads its flags.
//
// Each function's frame (see genFunction()): `push lr`, `push r7`, `mov r7,sp`, then
// `sub sp,sp,n` reserves Function::frameSize bytes (rounded up to whole words) of Local storage;
// emitEpilogue() undoes it with `mov sp,r7`, `pop r7`, `pop pc`. A Param's address is
// `r7 + 8 + 4*paramIndex` (past the saved r7 and return address); a Local's is its lowest address
// (see ir::localLowOffset()), so an array's element i is at base-plus-width*i - see
// genIndexAddr().
//
// Call arguments are pushed by the caller, last-declared one first, so the first argument ends
// up closest to the return address (matching Param 0's r7+8); the caller releases them with
// `add sp,sp,n` afterward.
//
// `*` uses hardware `muls` (full 32x32->32). `/`/`%` use hardware `sdiv`/`udiv`, which truncate
// toward zero. `<<`/`>>` use the hardware variable-count shift, `>>` arithmetic for a signed
// operand and logical for an unsigned one. Comparisons use `cmp` + a condition-code branch (signed
// or unsigned conditions by operand type). Branches start 16-bit and the assembler widens any
// whose target is out of range.
//
// Flash and RAM are two separate, non-overlapping address ranges (flash is real read-only ROM
// on this board), so generate() emits two regions: flash (kFlashBase: vector table + every
// instruction) and RAM (`ramorg`: every global, reserved with `ram n`, never in the image).
// Since RAM starts unknown, any global with a nonzero initial value needs an explicit copy,
// emitted as flash-resident code that runs once before `main`: inline in `_start` for a whole
// program, or in this object's kSTM32InitPrefix routine under separate compilation.
class STM32Codegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "stm32"; }
    std::string description() const override { return "STMicroelectronics STM32 (Cortex-M3)"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s32"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // `raw` is a whole-program flat binary (vector table included); the other five are
    // relocatable object formats for separate compilation.
    bool isObjectFormat(const std::string &format) const override { return format != "raw" && format != "asm"; }
    std::map<std::string, std::string> perFileAsm() const override;
    std::optional<std::string> assembleInProcess(const std::string &asmText,
                                                  const std::string &format) const override;
    std::optional<std::string> debugMap(const std::string &asmText, const std::string &format,
                                         const std::string &sourcePath) const override;
    void setDebugMapEnabled(bool enabled) override { debugMapEnabled_ = enabled; }
    std::optional<std::string> debugMapPreLink(const std::string &asmText,

                                                const std::string &sourcePath) const override;

   private:
    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);  // leaves the result in r0

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &branchIfTrue, bool isUnsigned);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);         // slot[idx] read
    void genAddrOf(const ir::Expr &operand);  // &slot or &slot[idx]
    void genLocalArrayInit(const ir::Slot *slot);  // stores arrayInit into a Local's frame slots
    void genConvert(const ir::Expr &e);
    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs": old in r0, rhs in r1, leaves
    // the raw (not yet renarrowed) result in r0. `type` is never wide here.
    // `rhsUnsigned`: `y` in `x op= y` is an unsigned int, so `/` and `%` divide unsigned even
    // though the IR converted `y` to `x`'s type.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               widthOfType(e.rhs->lhs->type) >= 4;
    }
    // Shared tail for CompoundAssign's indexed form and CompoundDerefAssign - r2 must already
    // hold the resolved address on entry and is preserved across evaluating e.rhs.
    void genCompoundThroughR2(const ir::Expr &e);

    // Leaves slot[idxExpr]'s effective address in `r2`.
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    // Only `long long` is wider than the native 32-bit int - the one type needing the r0:r1
    // register-pair convention below.
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    // log2 of an element type's width (1/2/4/8 bytes -> 0/1/2/3), the shift genIndexAddr() uses,
    // or -1 when the width isn't a power of two (genIndexAddr() then scales via a real multiply
    // instead - see scaleIndexByWidth()).
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            case 8: return 3;
            default: return -1;
        }
    }
    // Scales r0 (the index) by a struct element's non-power-of-two width via the hardware `muls`.
    void scaleIndexByWidth(Type t) {
        loadImm("r3", widthOfType(t));
        emit("muls", "r0,r3,r0");
    }
    // Loads a 32-bit constant with `movw` (plus `movt` when the top half is nonzero).
    void loadImm(const std::string &reg, int64_t value);
    // Loads a label's address with `movw`+`movt`.
    void loadAddr(const std::string &reg, const std::string &labelExpr);
    // Moves sp by `bytes` (a multiple of 4): `sub`/`add sp,sp,n`, or through r3 when n is too
    // large for an immediate.
    void adjustSp(int bytes);

    // Loads a value of `type` from the address in `addrReg` into r0 (or r0:r1 for `long long`),
    // sign- or zero-extending per signedness. `addrReg` must not be r0/r1.
    void loadOperand(const std::string &addrReg, Type type);
    // Stores r0 (or r0:r1, for `long long`) into `addrReg`, truncating to `type`'s width.
    void storeOperand(const std::string &addrReg, Type type);
    // Re-extends r0 from its low widthOf(to) bytes with `sxtb`/`sxth`/`uxtb`/`uxth`.
    void narrowR0To(Type to);

    // `long long` add/sub: ripples carry/borrow across the word pair with `adcs`/`sbcs`.
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    // `long long` multiply, keeping the low 64 bits of the true 128-bit product. No widening
    // 32x32->64 multiply instruction, so the low*low term is built via genMul64()'s bit-serial
    // shift-and-add loop.
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    // 32x32->64 unsigned widening multiply: {r1:r0} = r6(a) * r4(b), both consumed. Clobbers r0-r6.
    void genMul64();
    // Software 64-bit divide/modulo (no instruction here is wide enough): bit-serial
    // shift/compare/subtract long division.
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    // A `long long` shifted by a runtime count: a counted loop of 1-bit shifts, since the
    // hardware variable-count shift only operates within one 32-bit register.
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    // Negates the 64-bit value already in r0:r1, in place.
    void genNegate64();

    // Emits flash-resident startup code that copies `value` into the RAM address `label(slot)`
    // resolves to, since RAM content can't be preset in the image.
    void genGlobalInit(const std::string &ramLabel, Type type, long value);

    // Emits the epilogue needed at every `return` and at fall-off-the-end: releases the frame
    // with `mov sp,r7`, restores the caller's r7, then `pop pc`.
    void emitEpilogue();
    // The reset handler's first step: zeroes all of SRAM, since its power-on content is undefined.
    void emitStartupClear();

    // Loads `r7 + byteOffsetFromFp` into `reg` (negative uses `subs`). Uses r3 as scratch, never
    // as `reg` itself.
    void loadFrameWordAddr(const std::string &reg, int byteOffsetFromFp);
    // Loads a Local or Param Slot's effective address into `reg`: a Param's is
    // `r7 + 8 + 4*paramIndex`; a Local's is its lowest address (see ir::localLowOffset()).
    // Never called for a Global.
    void loadFrameAddr(const std::string &reg, const ir::Slot *slot);
    // Loads a Slot's effective address into `reg`: loadAddr() for Global, loadFrameAddr() otherwise.
    void loadSlotAddr(const std::string &reg, const ir::Slot *slot);
    // Loads one ir::ArrayInitElem's value into `reg` at runtime (literal via loadImm(), symbol
    // address via loadAddr(), including the Function case's thumb-bit adjustment) - used by
    // genLocalArrayInit() where genArrayElemInit() only targets a Global's static RAM word.
    void loadArrayInitElem(const std::string &reg, const ir::ArrayInitElem &e);

    static std::string label(const ir::Slot *slot) {
        if (slot->kind == ir::SlotKind::Global) return "g_" + slot->sourceName;
        if (slot->kind == ir::SlotKind::Param) {
            return "p_" + slot->ownerFunctionName + "_" + std::to_string(slot->paramIndex);
        }
        return slot->sourceName + "_" + std::to_string(slot->id);
    }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    std::string allocTemp() { return "t" + std::to_string(tempCounter_++); }
    // Reserves RAM for a Global scalar slot (`ram n`). A Local/Param's storage lives in its own
    // stack frame instead.
    void declareTemp(const std::string &lbl, Type type);
    // Reserves `widthOfType(elemType)*arraySize` RAM bytes (`ram n`) for a Global array slot.
    // Never called for a Local array.
    void declareArray(const std::string &lbl, size_t count, Type elemType);
    // Flash-resident code writing one array element into the RAM cell at `lbl+offset` (bytes).
    // Only used for a Global array's static initializer; see genLocalArrayInit() for Locals.
    void genArrayElemInit(const std::string &lbl, size_t offset, Type elemType, const ir::ArrayInitElem &e);
    std::string newLabel() { return "L" + std::to_string(labelCounter_++); }
    // Maps an ir::Stmt::labelId (switch's own Label/Goto - see IR.h) to this
    // backend's own label text, generated the first time either a Label
    // defining it or a Goto referencing it is seen.
    std::string irLabel(int id) {
        auto it = irLabels_.find(id);
        if (it != irLabels_.end()) return it->second;
        std::string name = newLabel();
        irLabels_[id] = name;
        return name;
    }

    // emit()/emitLabel()/emitRaw()/emitEquate()/emitVerbatim() and `code_`
    // itself come from TextCodegenBase (see Codegen.h) - shared by every
    // line-oriented-assembly backend, not just this one.
    std::vector<std::string> ramTrailer_;  // RAM: "label: ram N" reservation lines, emitted once at the end
    std::map<std::string, std::string> perFileAsm_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);

    int tempCounter_ = 0;
    int labelCounter_ = 0;
    // The current function's Function::frameSize, read by emitEpilogue() at every `return`.
    int frameSize_ = 0;
    // One entry per open loop (innermost last): {continue label, break label}.
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;  // see irLabel()
};

}  // namespace rcc
