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

// Generates PowerPC assembly (see PowerPCAssembler.h) for 32-bit classic PowerPC. `generate()`
// returns a self-contained program loaded at a fixed address (`kBaseAddress`), no
// OS/bootloader, halting in a self-branch infinite loop.
//
// Every argument is pushed on the stack as a whole word (a `long long` as two, low word first),
// right to left, and the caller pops them; see genFunction() for the frame layout.
//
// Register assignment:
//   r3 ("t0") - "ac", genExpr()'s own result; main's result when the halt loop is reached
//   r4 ("t1") - the other operand in a binary op; the high word of a `long long` in t1:t0
//   r5 ("t2") - holds a computed address when dereferencing one
//   r6-r9 ("t3"-"t6") - scratch for wide operations
//   r1 ("sp") - the hardware stack pointer, used both to save one operand across evaluating the
//               other and for every call
//   r0        - scratch, used only to shuttle the link register through `mflr`/`mtlr`
//   r31 ("fp") - the frame pointer: set once per call in genFunction()'s prologue and held fixed
//               for that activation; every Local/Param addresses relative to it (slotDisp()).
//
// Every global load/store first loads the address into `t2` via `lis`+`ori`.
//
// `%` is synthesized from `divw`/`divwu`, `mullw` and `subf` (genDivMod()). `>>` is `sraw` for a
// signed operand and `srw` for an unsigned one. Comparisons use `cmpw`/`cmplw` plus a
// conditional branch to materialize the 0/1 boolean (genCompare()).
class PowerPCCodegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "powerpc"; }
    std::string description() const override { return "PowerPC (32-bit)"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".sppc"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // `raw` is this backend's own whole-program flat binary; the other five
    // mean a real relocatable object file for separate compilation.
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
    // Restores `fp`/the link register from the words genFunction()'s
    // prologue saved them to, and leaves `sp` back where it was on entry.
    // Shared by the fall-through return and every early `return`. Never
    // emits `blr` itself - the caller emits that right after.
    void emitEpilogue();
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);  // leaves the result in t0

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
    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs" step: `old`
    // already in t0, `rhs` already in t1, leaves the raw new value in t0.
    // `type` is never wide here (IRBuilder.cpp guarantees it).
    // `rhsUnsigned`: `y` in `x op= y` is an unsigned int, so `/` and `%` divide unsigned even
    // though the IR has already converted `y` to `x`'s type (see compoundRhsUnsigned()).
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               widthOfType(e.rhs->lhs->type) >= 4;
    }
    // Shared tail for indexed CompoundAssign/CompoundDerefAssign; t2 must
    // already hold the resolved address on entry and is preserved across
    // evaluating `e.rhs` via the real hardware stack (PowerPC has no
    // dedicated push/pop).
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
    // Loads a value of `type` from the address in `addrReg` into `reg` (or
    // `t1:reg`, high:low, for a `long long`), sign/zero-extending a
    // narrower-than-native-int source.
    void loadOperand(const std::string &addrReg, const std::string &reg, Type type);
    // Stores `reg` (or `t1:reg`) into the address in `addrReg`, truncating
    // to `type`'s width.
    void storeOperand(const std::string &addrReg, const std::string &reg, Type type);
    // Loads a value of `type` from `fp+disp` directly (the Local/Param fast
    // path), without a separate address computation.
    void loadOperandDisp(int disp, const std::string &reg, Type type);
    void storeOperandDisp(int disp, const std::string &reg, Type type);
    void narrowT0To(Type to);
    void genConvert(const ir::Expr &e);
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    // Software 64-bit divide/modulo (no 32-bit PowerPC instruction is wide
    // enough); same bit-serial algorithm as I386Codegen.cpp's/
    // MipsCodegen.cpp's genWideDivMod(). Leaves the result in t1:t0.
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    // Negates the 64-bit value already in t1:t0 (hi:lo), in place.
    void genNegate64();

    // Leaves slot[idxExpr]'s own effective address in `t2`.
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    // Loads `lbl`'s address into register `reg` (lis+ori).
    void loadAddress(const std::string &reg, const std::string &lbl);

    // Loads a compile-time-known 32-bit literal into `reg` - `li` when it
    // fits 16 bits signed, `lis`+`ori` otherwise.
    void loadImmediate(const std::string &reg, int32_t v);

    // A Global loads/stores through its address label; a Local or Param
    // goes straight through `ldindd`/`stindd fp,reg,slotDisp(slot)`. Never
    // called with `reg` equal to "t2" (the Global path's own scratch
    // register).
    void loadSlotValue(const std::string &reg, const ir::Slot *slot);
    void storeSlotValue(const ir::Slot *slot, const std::string &reg);

    // Only for a Global: a real separate-compilation label shared by every
    // file referencing this symbol by name.
    static std::string label(const ir::Slot *slot) { return "g_" + slot->sourceName; }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    // A Local or Param's signed byte displacement from `fp`. genFunction()'s
    // prologue leaves `fp` pointing at the saved-old-`fp` word, with the
    // return address above it and the caller's pushed arguments (param 0
    // closest) above that - so a Param's displacement is `+frameOffset`, and
    // a Local's is its lowest address (see ir::localLowOffset()), with an
    // array's element i or a wide value's later words above it.
    int slotDisp(const ir::Slot *slot) const {
        if (slot->kind == ir::SlotKind::Param) {
            // A char/short argument is pushed as a whole word; big-endian puts its value in the
            // word's last bytes.
            int w = widthOfType(slot->type);
            return slot->frameOffset + (slot->arraySize == 0 && w < 4 ? 4 - w : 0);
        }
        return -ir::localLowOffset(*slot, typeWidths());
    }

    void declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType);
    std::string arrayElemText(const ir::ArrayInitElem &e);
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

    std::vector<std::string> trailer_;  // "label: dw v0, v1, ..." data lines, emitted once at the end
    std::map<std::string, std::string> perFileAsm_;

    int labelCounter_ = 0;
    // One entry per currently-open loop (innermost last): {continue label,
    // break label}.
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
