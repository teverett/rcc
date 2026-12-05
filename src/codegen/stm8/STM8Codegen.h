#pragma once

#include <map>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates STM8 assembly (ST syntax, see STM8Assembler.h) for the IR built by IRBuilder.
// `generate()` returns a complete flash image for the STM8S208 memory map: the interrupt vector
// table at 0x8000 (reset enters `_start`), a startup sequence that zeroes all of RAM (it is
// undefined at power-on), runs every global initializer and calls `main`, then halts in a
// `jra` loop with main's result in `x` (and the `ac` cell).
//
// The STM8 has an 8-bit accumulator `a` and two 16-bit index registers `x`/`y`, not enough to hold
// every live operand of an arbitrarily deep expression tree, so values in flight live in fixed RAM
// cells (`ac`, `bc`/`cx`/`dx`, `ptr`, see stm8SharedCells()), with `x`/`y` as transit registers.
// `fp`/`fsp` are a software frame pointer/stack pointer over a frame stack below the hardware
// stack. Every multi-byte value is big-endian (`LDW` stores a word's high byte at the lower
// address); `long`/`long long` are 2/4 such words, most significant first.
//
// Binary operators keep the left operand on the hardware stack (`pushw x`/`popw x`) while the
// right one is evaluated. `*` composes three hardware `MUL X,A` (8x8->16) multiplies; `/` and `%`
// use the 16/16 `DIVW X,Y` on magnitudes, restoring the signs for signed operands. `long`/
// `long long` arithmetic goes byte-serially through `a` with ADC/SBC/RLC/RRC chains (multiply and
// divide are shift-and-add / restoring shift-subtract loops).
//
// A conditional branch whose target is a C-level label (if/while/&&/||/?:) is a relative JRxx
// with the opposite condition over a `jp`, so it reaches any distance; only branches inside a
// fixed-size instruction sequence use a plain JRxx.
class STM8Codegen : public Backend, protected TextCodegenBase {
   public:
    static std::string wideScratch(const char *role, int i) { return std::string("w") + role + std::to_string(i); }

    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "stm8"; }
    std::string description() const override { return "STMicroelectronics STM8"; }
    TypeWidths typeWidths() const override { return {1, 2, 2, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s8m"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // "raw" is a whole-program flash image; every other format is a relocatable object file for
    // separate compilation.
    bool isObjectFormat(const std::string &format) const override { return format != "raw" && format != "asm"; }
    bool parsesOwnAsmSyntax() const override { return true; }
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
    void genExpr(const ir::Expr &e);  // leaves a narrow result in `ac`, a wide one on the hardware stack

    // Saves the caller's `fp`, points `fp` at the saved word, and reserves the function's locals
    // below it; genEpilogue() reverses this at every return site.
    void genPrologue(const ir::Function &fn);
    void genEpilogue(const ir::Function &fn);

    // Pushes `cell`'s word onto the software frame stack (decrements `fsp` by 2, then stores).
    void pushFrameWord(const std::string &cell);

    // Leaves a Slot's storage address in `x`: a Global's label, a Param's `fp + frameOffset`, or a
    // Local's `fp - offset` (a Local array's element 0, its lowest address).
    void genSlotAddress(const ir::Slot *slot);

    // Global initializer code (run once at startup) for `slot`'s initial value.
    void genGlobalInit(const ir::Slot *slot);

    // A conditional jump to `target` at any distance: the opposite JRxx over a `jp`.
    void emitBranch(const std::string &jr, const std::string &target);
    // `ac` = 1 if the last comparison's flags satisfy `jr`, else 0.
    void materializeFlag(const std::string &jr);

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned);
    void emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    // After genExpr(e), leaves Z set iff `e` is zero; a wide value is popped off the hardware stack.
    void testTruthy(const ir::Expr &e);
    void genBitwise(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    // 16x16->16 product of `bc` and `dx` from three `MUL X,A`, into `ac` (`mc`/`lc` scratch).
    void genNarrowMul();
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    // `ac` = `dx` / `bc` (or `dx` % `bc`), signed or unsigned; `lc`/`sg` scratch.
    void genNarrowDivMod(bool wantRemainder, bool isUnsigned);
    void genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    // Shifts `bc` left or right by the count in `lc`, leaving the result in `ac`.
    void genNarrowShiftLoop(bool isLeft, bool isUnsigned);
    void genIndex(const ir::Expr &e);         // slot[idx] read
    void genAddrOf(const ir::Expr &operand);  // &slot or &slot[idx]
    void genConvert(const ir::Expr &e);

    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs" step; `bc` holds `old` and `ac`
    // holds `rhs`. Leaves the raw (not yet narrowed) result in `ac`. `type` is never wide here.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    // `x op= y` with an unsigned int-or-wider `y` is an unsigned operation even when `x` is signed;
    // the IR wraps `y` in a Convert to `x`'s type, so look through it.
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               widthOfType(e.rhs->lhs->type) >= 2;
    }
    // Shared tail for CompoundAssign's indexed form and CompoundDerefAssign; `ptr` holds the
    // resolved address on entry.
    void genCompoundThroughPtr(const ir::Expr &e);
    // Re-narrows a raw genCompoundOp() result in `ac` to `to`'s width/signedness.
    void narrowAcTo(Type to);

    // Leaves slot[idxExpr]'s effective address in the `ptr` cell.
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    int wordCountOf(Type t) const { return widthOfType(t) / 2; }
    // log2 of the element width, the number of `sllw x` genIndexAddr() scales an index by.
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            default: return 3;
        }
    }

    // Assumes `x` holds the storage address. A `char` touches one byte, sign/zero-extended into
    // `ac`; every wider type is one word.
    void loadOperand(Type type);
    void storeOperand(Type type);

    // `wideScratch(role,i)` names word i (0 = least significant) of a role's scratch value.
    // Pops `words` words off the hardware stack (least significant on top) into `role`'s cells.
    void popWideInto(const char *role, int words);
    // Pushes `role`'s cells onto the hardware stack, least significant word on top.
    void pushWideFrom(const char *role, int words);
    // Leaves word `wordIndex`'s (0 = least significant) address in `x`; storage is most
    // significant word first.
    void genWideWordAddr(const ir::Slot *slot, int words, int wordIndex);
    void genWideLoad(const ir::Slot *slot, int words);
    void genWideLoadLiteral(long value, int words);
    void genWideStore(const ir::Slot *slot, int words);
    // genWideWordAddr()'s layout with the base address read from `addrCell` at runtime.
    void pushWideFromAddress(const std::string &addrCell, int words);
    void popWideToAddress(const std::string &addrCell, int words);
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words);
    void genWideNegate(int words);
    // Two's-complement negation of `role`'s cells in place.
    void negateCells(const char *role, int words);
    void genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words);
    void genWideEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual, int words);
    void genWideLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned, int words);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned, int words);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned, int words);
    // Leaves `a` as 0xFF if the signed byte already in `a` is negative, else 0x00.
    void genSignFillByte();

    // Assumes `x` holds a target address; reads/writes one word and leaves `x` clobbered.
    void storeIndirect(const std::string &src);
    void loadIndirect(const std::string &dst);

    void copy16(const std::string &dst, const std::string &src);

    static std::string label(const ir::Slot *slot) {
        if (slot->kind == ir::SlotKind::Global) return "g_" + slot->sourceName;
        if (slot->kind == ir::SlotKind::Param) {
            return "p_" + slot->ownerFunctionName + "_" + std::to_string(slot->paramIndex);
        }
        return slot->sourceName + "_" + std::to_string(slot->id);
    }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    std::string arrayElemText(const ir::ArrayInitElem &e);
    std::string newLabel() { return "L" + std::to_string(labelCounter_++); }
    // Maps an ir::Stmt::labelId (switch's own Label/Goto - see IR.h) to this backend's own label.
    std::string irLabel(int id) {
        auto it = irLabels_.find(id);
        if (it != irLabels_.end()) return it->second;
        std::string name = newLabel();
        irLabels_[id] = name;
        return name;
    }

    std::vector<std::string> ramTrailer_;  // `label: ram N` lines, emitted once at the end
    std::map<std::string, std::string> perFileAsm_;

    int labelCounter_ = 0;
    const ir::Function *currentFunction_ = nullptr;
    // One entry per open loop (innermost last): {continue label, break label}.
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;  // see irLabel()

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);
};

}  // namespace rcc
