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

// Generates National Semiconductor Series 32000 assembly (NS32016, NS32032, NS32332, NS32532)
// for the IR built by IRBuilder. `generate()` returns a complete, self-contained program loaded at
// address 0, where the CPU starts after reset, with no OS or boot ROM: the entry sequence sets
// `sp`, calls main() and then idles in a `wait` loop with main()'s result in r0.
//
// `int`/`long` are 32 bits, `short` 16, `char` 8 and `long long` 64, kept in a register pair
// (`r1:r0`, high:low) and in memory as two little-endian double words, low word first.
//
// The calling convention is the Series 32000 one: the caller pushes the arguments right to left
// (a `long long` as its high then its low double word) and calls with `jsr`; the callee runs
// `enter [], n` (push fp, fp = sp, reserve n bytes of Locals) and returns with `exit []` and
// `ret 0`; the caller then pops its arguments with `adjsp`. After `enter`:
//   0(fp)  the caller's fp        4(fp)  the return address
//   8(fp)  argument 0, at a Param's frameOffset (IR.h reserves two native ints ahead of it)
//   -n(fp) Locals, below fp
// No register is live across a call - every intermediate value is spilled to the stack around a
// nested expression - so nothing needs saving. The result comes back in r0 (r1:r0 for a
// `long long`).
//
// Register roles:
//   r0     the accumulator: genExpr()'s result and the return value
//   r1     the other operand of a binary operation, or a wide value's high word
//   r2     a computed address being dereferenced (array/pointer indexing, `*`)
//   r3-r7  scratch for the wide-integer and division sequences
//
// A Global is addressed with absolute mode (`@g_name`), a Local/Param with frame memory mode
// (`d(fp)`), and a computed address with register relative mode (`0(r2)`). Branch displacements
// reach the whole 30-bit range, so every branch is a plain Bcond/BR.
class NS32kCodegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "ns32k"; }
    std::string description() const override { return "National Semiconductor Series 32000 (NS32016/NS32032/NS32332/NS32532)"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s32k"; }
    bool parsesOwnAsmSyntax() const override { return true; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // `raw` is this backend's whole-program flat binary; the other five mean a real relocatable
    // object file for separate compilation.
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
    // A memory operand that can be offset: absolute `@sym+disp` when `sym` is set, else
    // `disp(base)` with base fp or a general register.
    struct Mem {
        std::string sym;
        std::string base;
        int64_t disp = 0;
        Mem at(int64_t extra) const {
            Mem m = *this;
            m.disp += extra;
            return m;
        }
        std::string text() const;
    };

    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);  // leaves the result in r0 (or r1:r0 for a long long)

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);
    void genLocalArrayInit(const ir::Slot *slot);
    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs" step: `old` in r0, `rhs` in r1
    // (both at `type`'s width/signedness); leaves the raw new value in r0. Never touches r2.
    // `rhsUnsigned`: `y` in `x op= y` is an unsigned int, so `/` and `%` divide unsigned.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               widthOfType(e.rhs->lhs->type) >= 4;
    }
    // CompoundAssign's indexed form and CompoundDerefAssign: r2 holds the target address on entry.
    void genCompoundThroughR2(const ir::Expr &e);
    // 32-bit divide of r1 (dividend) by r0 (divisor), leaving the quotient or remainder in r0.
    void genDivide32(bool wantRemainder, bool isUnsigned);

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
    void loadMem(const Mem &mem, Type type);
    void storeMem(const Mem &mem, Type type);
    void narrowR0To(Type to);
    void genConvert(const ir::Expr &e);
    void pushWide();          // pushes r1:r0, leaving its low word at the lower address
    void popWide(const std::string &lo, const std::string &hi);
    void genWideAddSub(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void genNegate64(const std::string &lo, const std::string &hi);
    void testR0(const ir::Expr &e);  // sets Z from r0 (or r1:r0 when `e` is wide)

    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);  // leaves the address in r2
    void loadSlotAddr(const std::string &reg, const ir::Slot *slot);
    // A Global's absolute address, a Param's `frameOffset(fp)` or a Local's lowest address
    // (`-ir::localLowOffset()(fp)`), so a Local array or `long long` ascends from it like a Global.
    Mem slotMem(const ir::Slot *slot) const;
    void loadSlotValue(const ir::Slot *slot) { loadMem(slotMem(slot), slot->type); }
    void storeSlotValue(const ir::Slot *slot) { storeMem(slotMem(slot), slot->type); }
    void loadImmediate(const std::string &reg, int32_t v);
    void popArgs(int bytes);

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

    std::vector<std::string> trailer_;  // "label: dw v0, v1, ..." data lines, emitted at the end
    std::map<std::string, std::string> perFileAsm_;
    int labelCounter_ = 0;
    std::vector<std::pair<std::string, std::string>> loopLabels_;  // {continue, break}, innermost last
    std::map<int, std::string> irLabels_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);
};

}  // namespace rcc
