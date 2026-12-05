#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates TMS320C6713 (TI C67x VLIW DSP) assembly, in TI's syntax, for the IR built by
// IRBuilder. Real C6000 code packs up to eight instructions into one execute packet and uses
// both register files; this backend issues one instruction per execute packet (the p bit is
// always 0) and uses only the B register file (B0..B15), so it never needs the cross path. User
// asm { } blocks may use the whole C67x instruction set, A side included (see
// Tms320C6713Assembler.h).
//
// Register convention (B3/B14/B15 have the TI C6000 ABI's roles; the rest is this backend's own):
//   B0  - genExpr()'s result; also the predicate of every conditional branch
//   B1  - the other operand of a binary op (the high word of a `long long` result)
//   B2  - scratch register for a computed address
//   B4..B12 - further scratch
//   B13 - always 0 (set once at entry and never written again); `ADD dst,src,B13` is a move
//   B14 - frame pointer
//   B15 - stack pointer
//   B3  - return address
//
// Frame layout relative to B14: `fp+0` is the caller's saved fp, `fp+4` the saved return
// address, a Param's address is `fp+frameOffset` (caller-pushed, right-to-left, caller cleanup),
// a Local's is `fp-localLowOffset(...)`.
//
// Every load/store address is built in a register first (MVK, or MVKL+MVKH, plus ADD for a base
// register) and accessed as `*Bn`.
//
// Pipeline hazards are handled with NOP padding, no scheduling: every branch is followed by 5
// NOPs, every LDB/LDH/LDW by 4 and every MPY/MPYH/MPYHL/MPYLH by 1 (SPRU733A's delay slots).
// Conditional branches are `[B0] B label` / `[!B0] B label` after a CMP* into B0.
//
// `int` and `long` are 32 bits; `long long` is a register pair (low word in B0, high in B1).
// The C67x has no integer divide, so `/` and `%` run a restoring-division loop (genDivModCore()
// for 32 bits, genWideDivMod() for 64). `int*int` is built from the 16x16 multiplies MPY/MPYHL/
// MPYLH (genMulLow32()), and a `long long` product adds a 32x32->64 shift-and-add loop for the
// low words (genMulFull32()).
class Tms320C6713Codegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "tms320c6713"; }
    std::string description() const override { return "Texas Instruments TMS320C6713 DSP"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".stms6713"; }
    // Whole-program flat binary only: this target has no relocatable object format, so no
    // separate compilation.
    std::vector<std::string> assembledFormats() const override { return {"raw"}; }
    std::map<std::string, std::string> perFileAsm() const override;
    std::optional<std::string> assembleInProcess(const std::string &asmText,
                                                  const std::string &format) const override;
    // Only "raw" (the one format this target lists at all - see
    // Backend::debugMap()'s own comment and assembledFormats() above).
    std::optional<std::string> debugMap(const std::string &asmText, const std::string &format,
                                         const std::string &sourcePath) const override;
    void setDebugMapEnabled(bool enabled) override { debugMapEnabled_ = enabled; }
    std::optional<std::string> debugMapPreLink(const std::string &asmText,

                                                const std::string &sourcePath) const override;

   private:
    void genFunction(const ir::FunctionBody &fn);
    void genEpilogue();
    void genStmt(const ir::Stmt &s);
    void emitSourceLine(int line);
    void genExpr(const ir::Expr &e);  // leaves the result in B0 (B1:B0 if wide)

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genNegate64();  // negates B1:B0 in place
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genDivModCore(bool wantRemainder, bool isUnsigned);  // B0=dividend, B1=divisor on entry
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);
    void genLocalArrayInit(const ir::Slot *slot);
    // B0=old,B1=rhs on entry; CompoundAssign/CompoundDerefAssign never target a wide type (see
    // IRBuilder.cpp's own rejectIfWide() - checked once there, not re-checked per backend).
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    void genCompoundThroughT2(const ir::Expr &e);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            case 8: return 3;
            default: return -1;
        }
    }

    // Materializes a compile-time-known 32-bit immediate into `reg` (MVK alone when it's
    // already the sign extension of its own low 16 bits, MVKL+MVKH otherwise).
    void loadImm32(const std::string &reg, int32_t v);
    // Loads `lbl`'s address into `reg` (MVKL+MVKH against the label).
    void loadAddress(const std::string &reg, const std::string &lbl);
    void loadSlotAddr(const std::string &reg, const ir::Slot *slot);

    // `reg += delta` (`delta` materialized into a scratch register first).
    void adjustReg(const std::string &reg, int32_t delta);
    // `dst = baseReg + byteOffset` (`byteOffset` materialized into `dst` first, then added).
    void computeAddr(const std::string &dst, const std::string &baseReg, int32_t byteOffset);
    // `reg = [SP+byteOffset]` / `[SP+byteOffset] = reg`, via B2 for the address (the
    // stack-relative scratch layout genWideDivMod() uses).
    void loadStack(const std::string &reg, int32_t byteOffset);
    void storeStack(const std::string &reg, int32_t byteOffset);

    void genPush(const std::string &reg);
    void genPop(const std::string &reg);
    void genPushWide(const std::string &lo, const std::string &hi);
    void genPopWide(const std::string &lo, const std::string &hi);

    // Emits `mnemonic src1,src2,dst` - TI's operand order, destination last.
    void op3(const std::string &mnemonic, const std::string &dst, const std::string &src1,
             const std::string &src2) {
        emit(mnemonic, src1 + "," + src2 + "," + dst);
    }
    // Emits `mnemonic base,reg` (LDB/LDH/LDW) plus the mandatory 4-NOP load delay.
    void emitLoad(const std::string &mnemonic, const std::string &base, const std::string &reg);
    // Emits `mnemonic base,reg` (STB/STH/STW); no delay.
    void emitStore(const std::string &mnemonic, const std::string &base, const std::string &reg);
    // Emits `mnemonic dst,src1,src2` (MPY/MPYH/MPYHL/MPYLH) plus the mandatory 1-cycle
    // multiply delay.
    void emitMul(const std::string &mnemonic, const std::string &dst, const std::string &src1,
                 const std::string &src2);
    // Emits an unconditional constant-displacement branch plus its mandatory 5-NOP delay.
    void emitBranch(const std::string &label);
    // Emits `[!B0] B label` / `[B0] B label` plus its mandatory 5-NOP delay.
    void emitBranchZ(bool branchIfZero, const std::string &label);
    // Emits a register branch (`B reg`) plus its mandatory 5-NOP delay.
    void emitBranchReg(const std::string &reg);

    void loadOperand(const std::string &addrReg, Type type);   // -> B0 (B1:B0 if wide)
    void storeOperand(const std::string &addrReg, Type type);  // B0 (B1:B0 if wide) -> memory
    void narrowB0To(Type to);
    void genConvert(const ir::Expr &e);

    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);  // -> B2

    // Low 32 bits of src1*src2 via the standard TI 16x16-decomposition sequence (sign-agnostic
    // - see this header's own comment).
    void genMulLow32(const std::string &dst, const std::string &src1, const std::string &src2);
    // Full unsigned 64-bit product of two 32-bit registers (outLo:outHi), via a 32-iteration
    // shift-and-add loop; used only for the `long long` multiply's low*low cross term, where
    // the carry into bit 32 actually matters (see this header's own comment).
    void genMulFull32(const std::string &aReg, const std::string &bReg, const std::string &outLo,
                       const std::string &outHi);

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

    // emit()/emitLabel()/emitRaw()/emitEquate()/emitVerbatim() and `code_`
    // itself come from TextCodegenBase (see Codegen.h) - shared by every
    // line-oriented-assembly backend, not just this one.
    std::vector<std::string> trailer_;
    std::map<std::string, std::string> perFileAsm_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;

    int labelCounter_ = 0;
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;
};

}  // namespace rcc
