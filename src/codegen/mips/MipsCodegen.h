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

// Generates MIPS assembly (see MipsAssembler.h) for the IR built by
// IRBuilder, using only MIPS I instructions, so the output runs on any
// MIPS I..IV or MIPS32 core (`--target=r4000` is a software-identical
// alias of `r10000`). Big-endian, 32-bit registers. `generate()` emits a
// self-contained program loaded at a fixed address (`kBaseAddress`),
// halting in a self-branch loop after `main` returns, with main's result
// in $t0.
//
// Register convention:
//   $t0 - genExpr()'s result register ("ac"); t1:t0 is a `long long` (hi:lo)
//   $t1 - the other operand in a binary op
//   $t2 - holds a computed address when dereferencing one
//   $t3-$t6 - scratch for wide arithmetic
//   $at - scratch for a comparison's SLT, and for the caller's saved
//         $fp while the epilogue restores it
//   $sp - hardware stack pointer: used both to save an operand across
//         evaluating the other in a binary expression, and for calls
//   $ra - hardware link register JAL/JALR set and JR reads
//   $fp - this call's frame pointer (o32's $s8); every prologue points
//         it at its own saved-fp word, giving each call (including
//         recursive ones) independent Local/Param storage
//
// This is rcc's own stack calling convention, not o32: arguments are
// pushed right-to-left as whole words (caller cleanup), so the frame
// layout relative to $fp is fp+0 the caller's saved $fp, fp+4 the saved
// $ra, then the params from fp+8 up. A char/short param's value sits in
// its word's last bytes (big-endian); a `long long` param or global
// keeps its low word at the lower address. Locals are below fp,
// reserved by the prologue's `ADDIU sp,sp,-N`.
//
// Every load/store goes through a base register plus a 16-bit
// displacement, so accessing a global first loads its address into $t2
// via LUI+ORI; the codegen spells its loads/stores with the dialect's
// `ldind`/`stind` family (see MipsAssembler.h).
//
// `*`/`/`/`%` use MULT(U)/DIV(U) and MFLO/MFHI. `<<` uses SLLV, `>>`
// SRAV for a signed operand and SRLV for an unsigned one. Comparisons
// use SLT/SLTU/SLTIU directly as the 1/0 boolean result.
//
// J/JAL/JR/JALR/BEQ/BNE all have a branch-delay slot (the following
// instruction always executes before the transfer takes effect); this
// backend always fills it with a NOP.
class MipsCodegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "r10000"; }
    std::string description() const override { return "MIPS I (R10000/R4000)"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".smips"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // `raw` is a whole-program flat binary; the other five are real
    // relocatable object files for separate compilation.
    bool isObjectFormat(const std::string &format) const override { return format != "raw" && format != "asm"; }
    std::map<std::string, std::string> perFileAsm() const override;
    std::optional<std::string> assembleInProcess(const std::string &asmText,
                                                  const std::string &format) const override;
    // Only the whole-program-final format(s) this target lists in
    // assembledFormats() (not a real relocatable object - see
    // Backend::debugMap()'s own comment) get a debug map; main.cpp's own
    // isObjectFormat() gate already keeps this from ever being called for
    // an object format, so no format check is needed here.
    std::optional<std::string> debugMap(const std::string &asmText, const std::string &format,
                                         const std::string &sourcePath) const override;
    void setDebugMapEnabled(bool enabled) override { debugMapEnabled_ = enabled; }
    std::optional<std::string> debugMapPreLink(const std::string &asmText,

                                                const std::string &sourcePath) const override;

   private:
    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);  // leaves the result in $t0

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);         // slot[idx] read
    void genAddrOf(const ir::Expr &operand);  // &slot or &slot[idx]
    void genLocalArrayInit(const ir::Slot *slot);  // stores arrayInit into a Local's own frame slots
    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs" step:
    // old in t0, rhs in t1, leaves the untruncated new value in t0.
    // `rhsUnsigned` is an unsigned int-or-wider right operand the IR has already converted to
    // `type` (see compoundRhsUnsigned()) - '/' and '%' divide unsigned when either that or
    // `type` itself (once it's already int-rank-or-wider - a *narrower* unsigned type promotes
    // to plain signed `int` first, same as a signed one) says so.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               rank(e.rhs->lhs->type.base) >= rank(BaseType::Int);
    }
    // Shared tail for CompoundAssign/CompoundDerefAssign; t2 must
    // already hold the resolved target address on entry.
    void genCompoundThroughT2(const ir::Expr &e);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    // log2 of an element type's width (1/2/4/8 bytes -> 0/1/2/3).
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            case 8: return 3;
            default: return -1;
        }
    }
    // Loads a value of `type` from `addrReg` into t0 (or t1:t0 for a
    // `long long`), sign- or zero-extending per its signedness.
    void loadOperand(const std::string &addrReg, Type type);
    // Stores t0 (or t1:t0) into `addrReg`, truncating to `type`'s width.
    void storeOperand(const std::string &addrReg, Type type);
    // Re-extends t0 from its low widthOf(to) bytes, per `to`'s signedness.
    void narrowT0To(Type to);
    void genConvert(const ir::Expr &e);
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    // Software 64-bit divide/modulo (no 32-bit MIPS instruction is wide
    // enough): bit-serial shift/compare/subtract long division. Leaves
    // the result in t1:t0.
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    // Negates the 64-bit value already in t1:t0 (hi:lo), in place.
    void genNegate64();

    // Leaves slot[idxExpr]'s effective address in $t2.
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    void loadAddress(const std::string &reg, const std::string &lbl);

    // Loads a plain (non-array) Global/Local/Param slot's address into
    // `reg`: a Global's fixed label address, or a Local/Param's
    // $fp-relative address computed in one ADDIU.
    void loadSlotAddr(const std::string &reg, const ir::Slot *slot);

    // Emits a 32-bit literal load into `reg`: ADDIU when it fits in 16
    // bits (sign-extended), LUI+ORI otherwise.
    void loadImm32(const std::string &reg, int32_t v);

    // Shared function-exit sequence (deallocate locals, restore
    // caller's $fp/$ra, JR ra); used by both the fall-through epilogue
    // and every explicit early `return`.
    void genEpilogue();

    // A Global's name-based label, or a Function's entry label. A
    // Local/Param never gets one; it's addressed via loadSlotAddr().
    static std::string label(const ir::Slot *slot) { return "g_" + slot->sourceName; }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    void declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType);
    std::string arrayElemText(const ir::ArrayInitElem &e);
    std::string newLabel() { return "L" + std::to_string(labelCounter_++); }
    std::string irLabel(int id) {
        auto it = irLabels_.find(id);
        if (it != irLabels_.end()) return it->second;
        std::string name = newLabel();
        irLabels_[id] = name;
        return name;
    }

    std::vector<std::string> trailer_;  // "label: dw v0, v1, ..." data lines, emitted once at the end
    std::map<std::string, std::string> perFileAsm_;

    int labelCounter_ = 0;
    // One entry per currently-open loop (innermost last): {continue
    // label, break label}.
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;  // see irLabel()

    // Debug-map-only - see Pdp7Codegen.h's own comment on the identical
    // members there, which this mirrors exactly.
    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);
};

}  // namespace rcc
