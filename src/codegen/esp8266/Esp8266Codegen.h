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

// Generates Xtensa LX106 assembly (see Esp8266Assembler.h) for the IR built by IRBuilder,
// targeting the ESP8266's own call0 ABI (no register windowing - see Esp8266Assembler.h's own
// header comment). `generate()` emits a self-contained program loaded at `kEsp8266IRamBase`,
// halting in a self-jump loop after `main` returns. `int`/`long` are 32 bits.
//
// This backend passes every call argument on the stack, caller-cleanup style - the same
// deliberate simplification Riscv32Codegen.h/MipsCodegen.h/SparcCodegen.h make, not Xtensa's own
// real (unused here) windowed-call argument convention.
//
// Register convention (Xtensa has no hardwired zero register, unlike RISC-V/MIPS - every
// register below is a plain, general-purpose `aN`; the names are this dialect's own role
// aliases, accepted by Esp8266Assembler.h alongside the bare `aN` form):
//   a0  (ra) - hardware return-address register: `call0`/`callx0` set it, `ret` reads it
//   a1  (sp) - software stack-pointer convention (Xtensa has no hardware SP)
//   a2  (t0) - genExpr()'s result register ("ac")
//   a3  (t1) - the other operand in a binary op
//   a4  (t2) - holds a computed address when dereferencing one
//   a5  (fp) - this call's frame pointer; every prologue points it at its own saved-fp word
//   a6  (s1) - scratch for a comparison's boolean result and the caller's saved `fp` while the
//              epilogue restores it (this dialect's own stand-in for MipsCodegen.h's `$at`)
//   a7-a10 (t3-t6) - wide (long long)/multiply scratch
//
// Frame layout relative to `fp`: fp+0 is the caller's saved `fp`, fp+4 the saved `ra`, param i
// at fp+8+4*i (right-to-left push, caller cleanup); locals are below fp, reserved by the
// prologue's `addi sp,sp,-N` (falling back to a `movi`+`add` sequence - see addImm() - once N
// exceeds `addi`'s own signed 8-bit range, narrower than RISC-V's 12-bit one).
//
// Xtensa has no absolute-addressing memory operand and no `lui`-style wide-immediate
// instruction: every load/store goes through a base register plus a scaled displacement, and a
// 32-bit constant or label address loads through `l32r` from this file's own literal pool (see
// litPool_) - always placed before the code that reads it (Xtensa's own `l32r` is backward-only;
// see Esp8266Assembler.h), so loadImm32()/loadAddress() append a pool entry and `generate()`
// emits the whole pool before any function body.
//
// `*` uses the real hardware `mull` (confirmed present - MUL32 option); `/`/`%` are a software
// shift-subtract loop (no DIV32 option on this core). Xtensa has no SLT-style compare-to-
// register instruction at all, so every comparison (`<`,`<=`,`>`,`>=`,`==`,`!=`) synthesizes its
// 0/1 boolean through safeBranch()+`movi`, and every conditional branch in `if`/`while`/`&&`/
// `||` goes through safeBranch() too: Xtensa's own conditional branches have only an 8- or
// 12-bit signed displacement (far smaller than RISC-V's), so every one here is a short branch
// over a `j` (18-bit range, ample for this target's whole 32KB IRAM image) rather than a direct
// branch to a possibly-far target - see M6502Codegen.h's identical safeBranch() pattern, which
// this mirrors exactly for the same reason.
class Esp8266Codegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "esp8266"; }
    std::string description() const override { return "Espressif ESP8266 (Xtensa LX106, call0 ABI)"; }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".sesp8266"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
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
    // Falls back to a `movi`+`add` pair once `v` exceeds `addi`'s signed 8-bit range.
    void addImm(const std::string &dst, const std::string &src, int32_t v);

    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);  // leaves the result in t0

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);
    void genLocalArrayInit(const ir::Slot *slot);
    // `rhsUnsigned` is an unsigned int-or-wider right operand the IR has already converted to
    // `type` (see compoundRhsUnsigned()) - '/' and '%' divide unsigned when either that or
    // `type` itself (once it's already int-rank-or-wider - a *narrower* unsigned type promotes
    // to plain signed `int` first, same as a signed one) says so.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               rank(e.rhs->lhs->type.base) >= rank(BaseType::Int);
    }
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
    void loadOperand(const std::string &addrReg, Type type);
    void storeOperand(const std::string &addrReg, Type type);
    void narrowT0To(Type to);
    void genConvert(const ir::Expr &e);
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    // PRECONDITION: two 64-bit pairs already pushed on the stack, most-recent (rhs) on top -
    // each pushed as `s32i hi,sp,0` then `s32i lo,sp,4` after `addi sp,sp,-8` (lhs pushed
    // first, then rhs, matching genWideDivMod()'s own push order). Runs the bit-serial
    // restoring-division loop in place and leaves the 64-bit remainder at sp+16/20 and the
    // 64-bit quotient at sp+24/28 - callers read whichever they need and are responsible for
    // releasing the whole 52-byte scratch region (`addi sp,sp,52`) themselves.
    void divModCoreOnStack(bool isUnsigned);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void genNegate64();

    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);
    void loadAddress(const std::string &reg, const std::string &lbl);
    void loadSlotAddr(const std::string &reg, const ir::Slot *slot);
    // Emits an `l32r` from a fresh literal-pool slot: plain immediates use `movi` directly when
    // they fit its signed 12-bit range, falling back to the pool otherwise.
    void loadImm32(const std::string &reg, int32_t v);

    // dst = (unsigned(a) < unsigned(b)) ? 1 : 0 - Xtensa has no SLTU; every unsigned-less-than
    // test (comparisons, and the carry/borrow detection genWideAdd()/genWideMul() need) goes
    // through this: `bltu` to a near label, `movi` 0/1.
    void genUnsignedLess(const std::string &dst, const std::string &a, const std::string &b);
    // A conditional branch whose own target may be arbitrarily far away: a short branch (the
    // condition's own real opcode) over an 18-bit-range `j`, exactly mirroring M6502Codegen.h's
    // identical-purpose safeBranch(). `branchMnemonic` is a 2-register Xtensa branch mnemonic
    // (beq/bne/blt/bge/bltu/bgeu/...); `a`/`b` are its two register operands.
    void safeBranch(const std::string &branchMnemonic, const std::string &a, const std::string &b,
                     const std::string &targetIfTaken, const std::string &targetIfNot);
    // Same, for the one-register zero-compare family (beqz/bnez/bltz/bgez).
    void safeBranchZ(const std::string &branchMnemonic, const std::string &a, const std::string &targetIfTaken,
                      const std::string &targetIfNot);

    void genEpilogue();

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

    // "Lnn: dw <expr>" literal-pool lines (always exactly 4 bytes each - loadAddress()/
    // loadImm32()'s own output), emitted first so every entry's address stays a multiple of 4
    // for `l32r`'s own alignment requirement (see Esp8266Assembler.h); a template's possibly-
    // odd-width bytes go in flashTemplates_ instead, which nothing ever `l32r`s directly (only
    // litPool_'s own `dw <templateLabel>` entries hold its address).
    std::vector<std::string> litPool_;
    std::vector<std::string> flashTemplates_;  // global-initializer byte templates (db/dh/dw)
    std::vector<std::string> trailer_;  // "label: ram n" RAM reservations, emitted last (after ramorg)
    std::map<std::string, std::string> perFileAsm_;

    int labelCounter_ = 0;
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);
};

}  // namespace rcc
