#pragma once

#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "codegen/Codegen.h"
#include "codegen/parrotvm/ParrotVmAsm.h"
#include "ir/IR.h"

namespace rcc {

// Generates PIR (Parrot Intermediate Representation) text for the IR built by IRBuilder.
// Parrot has no raw-memory instruction and no fixed register count - its $I/$N/$S/$P
// registers are typed, per-sub, and allocated by IMCC (Parrot's PIR compiler), not by this
// backend. Every C type this backend supports is integer-valued, so the whole language maps
// onto Parrot's 64-bit $I registers plus one synthetic flat memory:
//
//  - A single global `ResizableIntegerArray` PMC (global name "$mem", the `mem` local in every
//    sub) is the entire address space, one cell per byte address. Every Slot - Global, Local,
//    Param, scalar or array - lives in it; a value is stored whole in the cell at its address,
//    wrapped to its C type's width. Only expression intermediates live in $I registers.
//    Address 0 is never allocated, so a null pointer never equals a real object's address.
//  - Globals are laid out once from address 1 up. Each call's frame is bump-allocated downward
//    from the top of `mem`; the stack pointer is regs[0] of a second ResizableIntegerArray
//    ("$regs"), and each sub keeps its own frame base in the `rcc_fp` local. A Local/Param's
//    offset within the frame is assigned in encounter order (localOffsets_).
//  - Calls use Parrot's own sub calls: `$I1000 = 'fn_<name>'(args)`. Every sub returns one int
//    (0 for a void C function), so a call through a function pointer needs no knowledge of the
//    callee. A function pointer is an index into "$funcs", a ResizablePMCArray of every
//    function's Sub PMC, since Parrot cannot call through an integer address.
//  - `_start` (the :main sub) builds those globals, calls main and passes its return value to
//    the `exit` op, so it becomes the process exit status.
//  - int and long are 32 bits and wrap; long long is the full 64-bit INTVAL. Parrot's `mod` op
//    rounds toward negative infinity, so C's `%` is computed from the truncating `div`.
//    unsigned long long comparisons, division, remainder and right shifts are built from
//    signed ops, since Parrot has no unsigned integer ops besides `lsr`.
//  - An `asm { }` block holds Parrot op instructions and labels, checked against Parrot's core
//    op table (ParrotVmAsm.h) and copied into the sub. Generated temporaries are numbered from
//    $I1000 up and generated labels start with `rcc`, so neither collides with asm code.
class ParrotVmCodegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "parrotvm"; }
    std::string description() const override { return "Parrot VM"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".pir"; }
    std::vector<std::string> assembledFormats() const override { return {"raw"}; }
    std::optional<std::string> assembleInProcess(const std::string &asmText,
                                                  const std::string &format) const override {
        if (format == "raw") return asmText;
        return std::nullopt;
    }
    std::map<std::string, std::string> perFileAsm() const override { return perFileAsm_; }
    bool parsesOwnAsmSyntax() const override { return true; }

   private:
    std::string indent() const override { return "   "; }

    void genFunction(const ir::FunctionBody &fn);
    void collectLocalDecls(const ir::Stmt *s);
    void emitEpilogueAndReturn(bool hasValue, const std::string &retReg);
    void genStmt(const ir::Stmt &s);
    // Evaluates `e` and returns the $I register holding its value.
    std::string genExpr(const ir::Expr &e);
    // Evaluates an addressable operand (Var/Index/Func) and returns the $I register holding
    // its mem[] address, or (Func) its $funcs index.
    std::string genAddress(const ir::Expr &e);

    std::string loadSlot(const ir::Slot *slot);
    void storeSlot(const ir::Slot *slot, const std::string &valueReg);
    std::string slotAddress(const ir::Slot *slot);
    std::string elementAddress(const ir::Slot *slot, const ir::Expr &idxExpr);

    std::string loadMem(const std::string &addrReg, Type t);
    void storeMem(const std::string &addrReg, const std::string &valueReg, Type t);
    // Wraps a value to `to`'s width and sign- or zero-extends it back to 64 bits.
    std::string narrow(const std::string &reg, Type to);
    long normalizeConst(long v, Type t) const;
    std::string loadConst(long v);
    bool isWideUnsigned(Type t) const;

    std::string genBinary(const ir::Expr &e);
    std::string applyBinOp(const std::string &op, const std::string &a, const std::string &b, Type type, int line);
    std::string unsignedLess(const std::string &a, const std::string &b);
    std::string unsignedDivMod(const std::string &a, const std::string &b, bool wantRemainder);
    std::string genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    std::string genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    std::string genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genCondBranch(const ir::Expr &cond, const std::string &Lfalse);
    std::string applyCompoundOp(const ir::Expr &e, const std::string &oldVal, const std::string &rhsVal);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    long slotUnits(const ir::Slot *slot) const {
        return static_cast<long>(slot->arraySize > 0 ? slot->arraySize : 1) * widthOfType(slot->type);
    }

    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }
    // sigil: "I" for an integer register, "P" for a PMC register (a looked-up Sub).
    std::string newReg(const std::string &sigil = "I") { return "$" + sigil + std::to_string(regCounter_++); }
    std::string newLabel() { return "rcc_L" + std::to_string(labelCounter_++); }
    std::string irLabel(int id) {
        auto it = irLabels_.find(id);
        if (it != irLabels_.end()) return it->second;
        std::string name = newLabel();
        irLabels_[id] = name;
        return name;
    }

    int funcIndex(const ir::Function *fn);

    std::map<std::string, std::string> perFileAsm_;

    // Global Slot -> fixed address in mem's low (globals) region, assigned once in generate().
    // Local/Param Slot -> offset within the current call's frame, reassigned per genFunction().
    std::unordered_map<const ir::Slot *, long> globalOffsets_;
    std::unordered_map<const ir::Slot *, long> localOffsets_;
    long currentFrameSize_ = 0;
    const ir::Function *currentFn_ = nullptr;

    // Labels defined and referenced by the current function's asm { } blocks.
    std::set<std::string> asmLabels_;
    std::vector<std::pair<std::string, int>> asmLabelRefs_;

    std::unordered_map<const ir::Function *, int> funcIndices_;
    std::vector<const ir::Function *> funcTable_;

    int regCounter_ = parrotvm::kFirstCodegenRegister;
    int labelCounter_ = 0;
    std::map<int, std::string> irLabels_;
    std::vector<std::pair<std::string, std::string>> loopLabels_;  // {continueLabel, breakLabel}
};

}  // namespace rcc
