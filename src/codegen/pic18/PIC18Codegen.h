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

// Generates PIC18 assembly for the IR built by IRBuilder, modeled on the
// PIC18F2420: 16 KB of program memory (8192 words, so the 20-bit absolute
// GOTO/CALL range never needs paging), 128 bytes of Access RAM (0x00-0x7F)
// with the SFRs at 0xF80-0xFFF reached through Access Bank offsets
// 0x80-0xFF (STATUS=0xFD8, FSR0L/FSR0H=0xFE9/0xFEA, INDF0/POSTINC0=
// 0xFEF/0xFEE, INTCON=0xFF2), and a 31-level hardware return stack.
// `generate()` returns a complete program starting at the reset vector,
// which calls `main` and then halts in an infinite loop with main's return
// value left in `ac`. Real recursion (direct or mutual) works, up to
// whatever depth the hardware return stack or `FSTACK` (below) allows first.
//
// Shared with PIC16Codegen.h: the Harvard code/data split and its startup
// code; the fixed 2-byte pseudo-registers (ac/bc/cx/dx); the SSTACK/SP
// software push/pop stack for saving a binary op's other operand across
// evaluating a subexpression; `ptr` as one byte. `int` is 16 bits;
// `long`/`long long` and floating point are rejected (requireNarrow()).
// `*` uses MULWF for two unsigned-char operands and shift-and-add
// otherwise; `/` and `%` are shift-and-subtract long division, signed or
// unsigned by operand type; comparisons and `>>` are unsigned when an
// operand is `unsigned int`, and `>>` of a signed value is arithmetic.
//
// Data lives only in Access RAM, so no BSR bank-select code is needed.
// Every Local/Param shares the one `FSTACK` region, so Access RAM holds
// every simultaneously live call's frame, not every function's storage at
// once.
//
// PIC18-specific code shapes:
//
// - ADDWFC/SUBWFB carry/borrow chains for 16-bit add/subtract.
// - STATUS<N>/<OV> for signed comparisons (the N-xor-OV rule), STATUS<C>
//   for unsigned ones.
// - FSR0/INDF0/POSTINC0 for indirect access.
// - MOVFF (a two-word register-to-register move bypassing W).
//
// Per-call frames: every Local and Param lives in a frame on `FSTACK`,
// addressed indirectly through FSR0 rather than in a fixed cell, so two
// live calls to the same function get distinct copies.
//
// `FP` (one byte) holds the address of the current call's frame: its
// Params (by paramIndex, 2 bytes each) followed by its Locals (by
// Slot::frameOffset - see slotFrameOffsetBytes()). A Local/Param's address
// is `FP + <compile-time offset>`; a Global's is a fixed symbol.
//
// The byte below `FP` (`FP-1`) holds the caller's saved `FP`: emitPrologue()
// saves it there and adopts `NFP` (computed by the caller immediately
// before `call`) as the new `FP`; emitEpilogue() restores it before every
// `return`.
//
// A call site computes the callee's frame address (`FP + frameSizeBytes_ +
// 1`), writes each argument into that frame via `ptr`, then hands the
// address to the callee in `NFP` right before `call`, recomputed after the
// arguments since an argument can itself contain a call.
//
// `FSTACK` is a fixed 48-byte region and nothing checks it for overflow,
// so recursion depth is bounded by it and by the hardware return stack.
//
// `objectMode` (separate compilation) assembles at code address 0 without
// the entry sequence; PIC18LinkerFactory.cpp's entry object supplies it.
// The fixed pseudo-registers become compile-time equates at the same
// addresses in every object. Each object's globals get relocatable
// data-space symbols, and their initial values (data memory has no initial
// contents) are written by that object's own init routine
// (kPIC18InitPrefix), which the entry sequence calls before `main`.
class PIC18Codegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "pic18"; }
    std::string description() const override { return "Microchip PIC18"; }
    TypeWidths typeWidths() const override { return {1, 2, 2, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".pic18"; }
    // `hex` is the whole-program Intel-HEX output; the other formats mean
    // a relocatable object file for separate compilation.
    std::vector<std::string> assembledFormats() const override {
        return {"hex", "coff", "elf", "macho", "aout", "objraw"};
    }
    bool isObjectFormat(const std::string &format) const override { return format != "hex" && format != "asm"; }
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
    void genExpr(const ir::Expr &e);  // leaves the result in the `ac` pseudo-register

    // `ac` and every other pseudo-register is a fixed 2 bytes, and the
    // 16-bit helpers (add16()/sub16(), shiftOneBit(), pushCell2()/
    // popCell2(), ...) are hardcoded to that width, so requireNarrow()
    // (called at the top of genExpr()) fails loudly on a wide
    // (long/long long) value. The one exception is `&expr`, whose
    // genAddrOf() call sites never call genExpr() on the operand's value.
    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    void requireNarrow(const ir::Expr &e) const;
    bool isUnsignedInt(Type t) const { return t.isUnsigned && widthOfType(t) >= 2; }
    // ac *= `width` (an element size): genIndexAddr()'s index scaling.
    void scaleAc(int width);
    void genConvert(const ir::Expr &e);

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert);
    void emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    // True for an operand promote() wrapped from a narrower unsigned type - exactly what
    // MULWF's 8x8->16 unsigned multiply computes without needing the generic shift-add loop.
    bool isUnsignedByteOperand(const ir::Expr &e) const;
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder);
    void genDivModCore(bool wantRemainder, bool isUnsigned);
    void genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);

    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);
    void genLocalArrayInit(const ir::Slot *slot);

    // CompoundAssign/CompoundDerefAssign's "new = old <op> rhs" step - `bc`
    // must already hold `old` and `ac` must already hold `rhs`. Leaves the
    // raw (not yet re-narrowed) new value in `ac`. `type` is never wide
    // here (IRBuilder.cpp's rejectIfWide()).
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const;
    // Shared tail for CompoundAssign's indexed form and
    // CompoundDerefAssign - `ptr` must already hold the resolved address.
    void genCompoundThroughPtr(const ir::Expr &e);
    // Re-narrows `ac` to `to`'s width/signedness after a raw
    // genCompoundOp() result.
    void narrowAcTo(Type to);

    // `slot`'s byte offset from `FP` within the current frame (Local/Param
    // only; a Global never goes through `FP`). A Param's paramIndex comes
    // first (2 bytes each), then a Local's frameOffset right after.
    int slotFrameOffsetBytes(const ir::Slot *slot) const {
        if (slot->kind == ir::SlotKind::Param) return slot->paramIndex * 2;
        return paramCount_ * 2 + slot->frameOffset - 2;
    }

    // Adopts `NFP` (computed and left by the caller) as this call's `FP`,
    // saving the caller's `FP` at the byte directly below it first.
    void emitPrologue();
    // Reverse, run before every `return`: restores the caller's `FP`.
    void emitEpilogue();

    // Sets `ptr` to `slot`'s effective Access Bank address: a fixed
    // compile-time label for a Global, or `FP` plus
    // slotFrameOffsetBytes() for a Local/Param.
    void slotAddrToPtr(const ir::Slot *slot);
    // `ac` = `slot`'s current value, sign/zero-extended into `ac`'s high
    // byte when `slot->type` is `char`.
    void loadSlotToAc(const ir::Slot *slot);
    // The reverse: writes `ac`'s low `widthOfType(slot->type)` byte(s)
    // into `slot`.
    void storeAcToSlot(const ir::Slot *slot);

    // Via FSR0L/INDF0/POSTINC0's hardware auto-increment (one instruction
    // fewer than PIC16's FSR/INDF-plus-INCF pair). `width` is 1 or 2;
    // loadAcIndirect()'s width == 1 case sign/zero-extends per
    // `isUnsigned`.
    void storeAcIndirect(int width);
    void loadAcIndirect(int width, bool isUnsigned);
    void signExtendAcHighByte(bool isUnsigned);
    void loadAcFromLabel(const std::string &lbl, int width, bool isUnsigned);
    void storeAcToLabel(const std::string &lbl, int width);

    // "movff src,dst\nmovff src+1,dst+1\n".
    void copy2(const std::string &dst, const std::string &src);
    void clear2(const std::string &lbl);
    void shiftOneBit(const std::string &lbl, bool isLeft, bool arithmetic = false);

    // 16-bit `dst = a + b` / `dst = a - b` via ADDWFC/SUBWFB's carry/
    // borrow chain.
    void add16(const std::string &dst, const std::string &a, const std::string &b);
    void sub16(const std::string &dst, const std::string &a, const std::string &b);
    void inc16(const std::string &lbl);
    void neg16(const std::string &lbl);
    void loadAcConst(uint16_t v);

    void testAcZero();
    void gotoIfZero(const std::string &target);
    void gotoIfNonZero(const std::string &target);

    // Runtime push/pop on the shared `SSTACK` region via `SP`/FSR0/
    // POSTINC0/INDF0.
    void pushCell2(const std::string &src);
    void popCell2(const std::string &dst);
    void pushPtrCell();
    void popPtrCell();

    // Emits startup code writing one array element's `width`-byte value
    // into its reserved RAM bytes starting at `base`.
    void emitInitElem(std::ostream &out, const std::string &base, int width, const ir::ArrayInitElem &e);

    static std::string label(const ir::Slot *slot) {
        if (slot->kind == ir::SlotKind::Global) return "g_" + slot->sourceName;
        if (slot->kind == ir::SlotKind::Param) {
            return "p_" + slot->ownerFunctionName + "_" + std::to_string(slot->paramIndex);
        }
        return slot->sourceName + "_" + std::to_string(slot->id);
    }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    std::string newLabel() { return "L" + std::to_string(labelCounter_++); }
    std::string irLabel(int id) {
        auto it = irLabels_.find(id);
        if (it != irLabels_.end()) return it->second;
        std::string name = newLabel();
        irLabels_[id] = name;
        return name;
    }

    void declareRam(const std::string &lbl, int count, bool zeroAtStart = true);

    // emit()/emitLabel()/emitRaw()/emitEquate()/emitVerbatim()/cat() and
    // `code_` itself come from TextCodegenBase (see Codegen.h).
    std::vector<std::string> ramDecls_;
    std::vector<std::pair<std::string, int>> zeroAtStart_;
    std::map<std::string, std::string> perFileAsm_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);

    // The function currently being generated's frame shape. Set once, at
    // the top of every genFunction() call, from fn.func->params.size()
    // and fn.func->frameSize.
    int paramCount_ = 0;
    int frameSizeBytes_ = 0;

    int labelCounter_ = 0;
    // One entry per currently-open loop (innermost last): {continue
    // label, break label}.
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;  // see irLabel()
};

}  // namespace rcc
