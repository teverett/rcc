#pragma once

#include <map>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates Renesas M16C/60 assembly (M16cAssembler.h's dialect, assembled to real M16C machine
// code) for the IR built by IRBuilder. `generate()` returns a complete, self-contained program
// loaded at a fixed address (`kBaseAddress`), halting in an infinite loop.
//
// Registers: `R0`-`R3` general, `A0`/`A1` address registers, `FB` frame base, `SP` the hardware
// stack. Every activation gets a real frame: `ENTER #n` (push FB, FB = SP, reserve n bytes of
// locals) and `EXITD` (SP = FB, pop FB, return). JSR pushes a 3-byte return address, so a
// Param lives at `FB+5+offset` (the IR's offsets assume a 2-byte one; see kParamBias). A Call's
// arguments are pushed last-declared first, so argument 0 ends up closest to the return address;
// the caller pops them back off after the call.
//
// `int` is 16 bits. `R0` holds genExpr()'s result; `R1` holds "the other operand" in a binary
// op. `A0` holds a computed address when dereferencing one; it's saved (via the stack) only
// across a nested subexpression that might itself compute another address into `A0`. `A1` is
// scratch: a copy of SP for the memory-to-memory multi-word operations (only MOV can address
// [SP+n] directly), or FB plus an offset outside dsp:8[FB]'s -128..127 reach.
//
// `*` uses `MUL.W src,R0` (32-bit product in R2R0); `/`/`%` use `DIVU.W` (unsigned) or `EXTS.W` +
// `DIV.W` (signed), which leave the quotient in R0 and the remainder in R2.
//
// `<<`/`>>` use `SHL.W`/`SHA.W` by R1H: the count is a signed operand (positive = left, negative
// = right), so `>>` negates it.
//
// A Jcnd only reaches -127..+128 bytes, so a branch to an arbitrary label is the inverse Jcnd
// over a `jmp`, which the assembler sizes to reach its target (see emitJcc()).
class M16cCodegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "m16c"; }
    std::string description() const override { return "Renesas M16C"; }
    TypeWidths typeWidths() const override { return {1, 2, 2, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s16c"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // `raw` is a whole-program flat binary; the other formats/`objraw` are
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
    void genExpr(const ir::Expr &e);  // leaves the result in R0

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &jumpIfTrue);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    // Leaves r0 holding 0/nonzero; a wide value's words are first ORed
    // together (it's true iff any word is nonzero).
    void testTruthy(const ir::Expr &e);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    // Shared divide tail of genDivMod(), driven directly off
    // r0=dividend/r1=divisor by genCompoundOp() too.
    void genDivModCore(bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);         // slot[idx] read
    void genAddrOf(const ir::Expr &operand);  // &slot or &slot[idx]
    void genLocalArrayInit(const ir::Slot *slot);  // stores arrayInit into a Local's own frame slots
    void genConvert(const ir::Expr &e);
    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs" step; old in
    // r0, rhs in r1, matching genBinary()'s own operand roles. Leaves the
    // untruncated new value in r0.
    // `rhsUnsigned` is an unsigned int-or-wider right operand the IR has already converted to
    // `type` (see compoundRhsUnsigned()) - '/' and '%' divide unsigned when either that or
    // `type` itself (once it's already int-rank-or-wider - a *narrower* unsigned type promotes
    // to plain signed `int` first, same as a signed one) says so.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               rank(e.rhs->lhs->type.base) >= rank(BaseType::Int);
    }
    // Shared tail for CompoundAssign's indexed form and CompoundDerefAssign;
    // `a0` must already hold the resolved address on entry.
    void genCompoundThroughA0(const ir::Expr &e);
    // Re-truncates r0 to `to`'s width, re-extending per its signedness.
    void narrowR0To(Type to);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    int wordCountOf(Type t) const { return widthOfType(t) / 2; }
    // A `long`/`long long` (multi-word integer) value, as opposed to a struct.
    bool isWideScalar(Type t) const { return isWide(t) && !isAggregateValue(t); }
    // log2 of the element width (1/2/4/8 bytes -> 0/1/2/3).
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            default: return 3;
        }
    }

    // Loads a value of `type` from effective-address text `mem` into r0, a
    // `char` sign- or zero-extended per its signedness (extendR0l()). A wide
    // type's words land on the stack instead (genWideLoad()).
    void loadOperand(const std::string &mem, Type type);
    // Stores r0 into `mem`, truncated to `type`'s width.
    void storeOperand(const std::string &mem, Type type);
    void extendR0l(Type type);
    void emitJcc(const std::string &jcc, const std::string &target);

    // `long`/`long long` values of word count N live on the stack as N
    // consecutive words, word 0 (least significant) closest to `sp`; in
    // memory (globals, frame slots, through a pointer) word 0 is likewise at
    // the lowest address.
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned, int words);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned, int words);
    void genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words);
    // Negates the `words`-word stack-top value in place (NOT every word,
    // then add 1 through the same carry chain as genWideAdd()).
    void genWideNegate(int words);
    // Pushes `slot`'s `words`-word value, word 0 ending up on top.
    void genWideLoad(const ir::Slot *slot, int words);
    void genWideLoadLiteral(long value, int words);
    // Pops `words` words off the stack into `slot`'s storage.
    void genWideStore(const ir::Slot *slot, int words);
    // Word `wordIndex` (0 = least significant) of `slot`'s multi-word
    // storage; each later word is 2 bytes higher. May emit code (see fbMem()).
    std::string wideWordOperand(const ir::Slot *slot, int wordIndex);
    // Leaves r1 holding 0xFFFF if r0 (already loaded) is negative, else 0
    // (clobbers r2).
    void genSignFillWord();
    // The operand text for FB+offset; may emit code that points a1 at it.
    std::string fbMem(int offset);

    // Leaves slot[idxExpr]'s effective address in `A0`.
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    // A Global or Function gets a name-based label (stable across separate
    // compilation); a Local/Param never crosses a file boundary and is
    // addressed relative to `FB` instead, with no label at all.
    static std::string label(const ir::Slot *slot) { return "g_" + slot->sourceName; }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    // JSR pushes a 3-byte return address, one byte more than the IR's
    // two-int reservation for return address and saved FB assumes.
    static constexpr int kParamBias = 1;

    // A Local/Param's frame-relative operand, e.g. "[fb-4]"/"[fb+6]". `FB`
    // points at this call's saved old `FB`; the return address and the
    // caller's pushed arguments (argument 0 closest) sit above it, so a
    // Param's address is `FB+frameOffset+kParamBias`. Locals live below `FB`,
    // reserved by ENTER; every Local is addressed by its lowest byte (see
    // ir::localLowOffset()), so a wide one's words ascend from there like a
    // global's. May emit code (see fbMem()).
    std::string frameOperand(const ir::Slot *slot) {
        if (slot->kind == ir::SlotKind::Param) return fbMem(slot->frameOffset + kParamBias);
        return fbMem(-ir::localLowOffset(*slot, typeWidths()));
    }

    // Operand text for a plain read/write of `slot`'s value.
    std::string operandOf(const ir::Slot *slot) {
        return slot->kind == ir::SlotKind::Global ? label(slot) : frameOperand(slot);
    }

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
    // One entry per open loop (innermost last): {continue label, break label}.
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
