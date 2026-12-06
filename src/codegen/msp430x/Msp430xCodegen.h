#pragma once

#include <map>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates MSP430 assembly (TI operand syntax - see Msp430xAssembler.h) for the IR built by
// IRBuilder. `generate()` returns a complete flat binary loaded at a fixed address
// (`kBaseAddress`) with no OS/boot loader; it halts in an infinite jump-to-self loop after
// `main()` returns (there's no hardware HALT/shutdown instruction on this CPU to rely on, so
// a self-loop is the only universal "stop here" idiom).
//
// This language's `int` is 16 bits (the MSP430's native word size), so no byte-sized (`.B`)
// instruction is ever emitted for an `int`. Live values use three general registers: `R4`
// (genExpr()'s result, the counterpart of other backends' "R0"), `R5` (the other operand of
// a binary op), `R6` (a computed address when dereferencing, via real register-indirect
// `@Rn` mode). `R7` is the dedicated frame-pointer register (see addr()). `SP` (`R1`) is the
// real hardware stack pointer: calls use real `CALL`/`RET`; every prologue/epilogue pushes/
// pops the caller's `R7` on it; the caller pushes arguments before `call` and pops them after
// return. Every call gets its own frame, so recursion is safe. `R9`-`R12` are reserved for
// the software multiply/divide helpers this backend always emits (see generate()) and are
// never live across any call this codegen itself emits.
//
// The MSP430 core has no multiply or divide instruction at all (hardware multiply is an
// optional memory-mapped peripheral this backend deliberately doesn't assume - see
// docs/platforms.md's own msp430x section), so `*` calls a shift-add software routine
// (`msp430x_mul16`, truncated low 16 bits - identical for signed and unsigned, like every
// other backend's plain multiply) and `/`/`%` call a binary long-division routine
// (`msp430x_udiv16`, wrapped by `msp430x_sdiv16` for signed operands).
//
// `<<`/`>>` have no variable-count hardware shift (`RLAM`/`RRUM`/`RRAM` only take a *constant*
// 1-4 count), so both loop one bit at a time: left shift is `RLA`; right shift is `CLRC` then
// `RRC` (zero-fills, unlike `RRA`'s sign-bit fill) for an unsigned value, `RRA` for a signed one.
//
// Comparisons use `CMP` + a signed branch directly (the MSP430's own condition codes already
// encode signed comparisons correctly). `CMP src,dst` sets flags from `dst - src`, so
// `CMP R5,R4` (R4=lhs, R5=rhs) computes `lhs - rhs` with no operand-order inversion needed.
//
// Every branch here is a short branch to an immediately-following label plus a full-range
// `BR` (see `safeBranch()`), since the MSP430's own conditional jumps can only reach ±511
// words from the next instruction.
class Msp430xCodegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "msp430x"; }
    bool parsesOwnAsmSyntax() const override { return true; }
    std::string description() const override { return "TI MSP430X (20-bit extended MSP430)"; }
    TypeWidths typeWidths() const override { return {1, 2, 2, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s430x"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "aout", "objraw"};
    }
    // `raw` is a whole-program flat binary; the other four are relocatable object formats.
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
    void genExpr(const ir::Expr &e);  // leaves the result in r4

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &branchIfTrue);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void testTruthy(const ir::Expr &e);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);
    void genLocalArrayInit(const ir::Slot *slot);
    void genConvert(const ir::Expr &e);
    // `rhsUnsigned` is an unsigned int-or-wider right operand the IR has already converted to
    // `type` (see compoundRhsUnsigned()) - '/' and '%' divide unsigned when either that or
    // `type` itself (once it's already int-rank-or-wider - a *narrower* unsigned type promotes
    // to plain signed `int` first, same as a signed one) says so.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               rank(e.rhs->lhs->type.base) >= rank(BaseType::Int);
    }
    void genCompoundThroughR6(const ir::Expr &e);
    void narrowR4To(Type to);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    int wordCountOf(Type t) const { return widthOfType(t) / 2; }
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            case 8: return 3;
            default: return -1;
        }
    }

    void loadOperand(const std::string &mem, Type type);
    void storeOperand(const std::string &mem, Type type);
    void loadIndirect(const std::string &addrReg, Type type);
    void storeIndirect(Type type);

    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned, int words);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned, int words);
    void genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words);
    void genWideNegate(int words);
    void genWideLoad(const ir::Slot *slot, int words);
    void genWideLoadLiteral(long value, int words);
    void genWideStore(const ir::Slot *slot, int words);
    std::string wideWordOperand(const ir::Slot *slot, int wordIndex) const;

    int localArrayBase(const ir::Slot *slot);
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    void safeBranch(const std::string &branchMnemonic, const std::string &targetIfTaken,
                     const std::string &targetIfNot);

    static std::string label(const ir::Slot *slot) { return "g_" + slot->sourceName; }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    // A Local/Param's frame-pointer-relative address text, e.g. "-4(r7)"/"6(r7)". After
    // genFunction()'s prologue, `r7` points at this call's saved old `r7`, with the return
    // address one word above it and the caller's pushed arguments above that (param 0
    // closest to the return address), so a Param's address is `r7+frameOffset`. Locals live
    // below `r7`.
    std::string addr(const ir::Slot *slot) const {
        if (slot->kind == ir::SlotKind::Param) {
            return std::to_string(slot->frameOffset) + "(r7)";
        }
        return "-" + std::to_string(ir::localOffsetDescendingWide(*slot, typeWidths())) + "(r7)";
    }

    std::string operandOf(const ir::Slot *slot) const {
        return slot->kind == ir::SlotKind::Global ? label(slot) : addr(slot);
    }

    void push(const std::string &src) { emit("push", src); }
    void pop(const std::string &dst) { emit("pop", dst); }

    std::string allocTemp() { return "t" + std::to_string(tempCounter_++); }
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

    // Emits the shift-add multiply and binary-division helper routines this backend's `*`/
    // `/`/`%` always call - see this header's own class comment.
    void emitRuntimeHelpers();

    std::vector<std::string> trailer_;
    std::map<std::string, std::string> perFileAsm_;

    int tempCounter_ = 0;
    int labelCounter_ = 0;
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);
};

}  // namespace rcc
