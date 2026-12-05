#pragma once

#include <map>
#include <optional>
#include <sstream>
#include <tuple>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates this project's own SM83 assembly dialect (real SM83 mnemonics - see
// SM83Assembler.h) from IR, for `--target=sm83-gameboy`: the Sharp SM83, the Nintendo Game Boy's
// CPU. Like ../z80/Z80Codegen.h this uses the memory-resident ac/bc/cx/dx/ptr pseudo-register
// design shared with ../i8080/I8080Codegen.h, since no register pair survives untouched across an
// arbitrary IR subexpression. SM83 is close enough to the Z80 that this backend starts from
// Z80Codegen's own instruction choices, but it differs in three ways SM83Assembler.h's own header
// comment explains in ISA terms:
//
//  - No IX, so there's no hardware frame-pointer register at all. Like the 8080 backend, the
//    frame pointer is a plain memory cell, `fp`, holding the address of the current call's saved
//    caller-fp slot (the same role Z80's `ix` plays). Unlike the 8080, SM83 has no single
//    instruction to load/store a register pair from/to a fixed address (not even HL - see below),
//    so every `fp` read/write goes through loadPairFromCell()/storePairToCell().
//  - No `LD rr,(nn)`/`LD (nn),rr` for any pair, including HL (SM83 repurposes those Z80 opcodes
//    as the auto-increment forms) - so every named 16-bit scratch cell (`ac`, `ptr`, the wide
//    cells, `fp`, a Global's own label) is read/written a byte at a time through `a`, via
//    loadPairFromCell()/storePairToCell(), never a bare `ld hl, [cell]`.
//  - No ED-prefixed instructions at all, so there's no ADC HL,ss/SBC HL,ss - only a plain,
//    carry-less ADD HL,ss. A 16-bit add with an incoming carry (word i>0 of a `long`/`long long`)
//    and every 16-bit subtract (there's no SBC HL,ss even for word 0) instead run through the
//    accumulator a byte at a time: emitAddHLDE()/emitSubHLDE() below. A multi-word `<`/`<=`/`>`/
///   `>=` additionally needs the subtraction's Z flag (to decide whether to keep checking lower
//    words) and its carry (the actual ordering) from the same word without one clobbering the
//    other once the zero test runs - emitWideCompareStep() captures the carry into a 0/0xFF byte
//    first.
//
// Still true on both chips: no hardware multiply/divide/variable-count shift, and no flag for
// signed less-than (same sign-bit-bias trick as the Z80/8080 backends). `int` is 16 bits. Every
// jump/call is a full 16-bit absolute address (the Game Boy's address space is 64KB, no banking
// support here - see docs/known-bugs.md).
//
// The program always runs from a Game Boy cartridge ROM: code and `const` data stay in ROM;
// every writable global and the pseudo-register cells above are `ram` labels (see
// SM83Assembler.h), placed from kGameboyRamBase in Work RAM. A global with a nonzero initializer
// keeps a ROM copy, `<label>__rom`, copied into RAM by kSM83RamInitLabel before `main` runs.
class SM83Codegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "sm83"; }
    std::string description() const override { return "Sharp SM83 (Nintendo Game Boy)"; }
    TypeWidths typeWidths() const override { return {1, 2, 2, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".ssm83"; }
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
    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned);
    void emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void emitDivMod(bool wantRemainder, bool isUnsigned);
    void genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);
    void genLocalArrayInit(const ir::Slot *slot);
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               widthOfType(e.rhs->lhs->type) >= 2;
    }
    void genCompoundThroughPtr(const ir::Expr &e);
    void narrowAcTo(Type to);

    int widthOfType(Type t) const;
    bool isWide(Type t) const;
    int wordCountOf(Type t) const;

    void loadOperand(Type type);
    void storeOperand(Type type);

    void genConvert(const ir::Expr &e);

    static std::string wideScratch(const char *role, int i) { return std::string("w") + role + std::to_string(i); }

    void popWideInto(const char *role, int words);
    void pushWideFrom(const char *role, int words);

    void genWideLoad(const ir::Slot *slot, int words);
    void genWideLoadLiteral(long value, int words);
    void genWideStore(const ir::Slot *slot, int words);
    void genWideLoadAtPtr(int words);
    void genWideStoreAtPtr(const char *role, int words);
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words);
    void genWideNegate(int words);
    void genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words);
    void genWideEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual, int words);
    void genWideLessCompare(const ir::Expr &a, const ir::Expr &b, bool invert, bool isUnsigned, int words);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned, int words);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned, int words);
    void emitWideAddCells(const char *dst, const char *src, int words);
    void emitWideSubCells(const char *dst, const char *src, int words);
    void emitWideRotateLeftCells(const char *role, int words);
    void emitWideShiftRightCells(const char *role, int words);
    void emitWideNegateCells(const char *role, int words);
    void genShiftCount(const ir::Expr &rhs);

    void testTruthy(const ir::Expr &e);

    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    // Leaves `slot`'s effective address in HL, computed fresh from the `fp` cell every time -
    // see this class's own header comment on why SM83 needs a software frame pointer at all,
    // and loadPairFromCell() below for why that's 4 instructions here instead of Z80's 2.
    void loadFrameAddr(const ir::Slot *slot, long extraBytes = 0);

    // Reads the 16-bit value at [HL] into (loReg, hiReg), low byte first; HL ends up pointing at
    // the high byte. Both bytes are read through [hl] directly (LD r,(HL) exists unchanged from
    // the Z80), not through a named cell, so this needs no accumulator round-trip.
    void readWordAt(const std::string &loReg, const std::string &hiReg);

    void storeAcIndirect();

    // Shifts the 16-bit cell `lbl` one bit via HL; `or a` clears the incoming carry (no explicit
    // clear-carry instruction exists), then RL/RR chains directly across L and H.
    void shiftOneBit(const std::string &lbl, bool isLeft);

    // The Z80/8080 backends' `ld hl,[cell]`/`ld [cell],hl` in one instruction doesn't exist here
    // (see this class's own header comment) - every named 16-bit cell is read/written a byte at a
    // time through `a`. `pair` is "hl", "de" or "bc"; `cell` may carry its own "+N" text offset
    // (e.g. a wide scratch cell's word index), exactly like every other label expression this
    // backend emits.
    void loadPairFromCell(const std::string &pair, const std::string &cell);
    void storePairToCell(const std::string &cell, const std::string &pair);
    // `copy16`/`loadPair`/`storePair` keep the Z80/8080-backend names used throughout the ported
    // genWide*/gen* routines below, each a thin call to the two primitives above.
    void copy16(const std::string &dst, const std::string &src) { loadPairFromCell("hl", src); storePairToCell(dst, "hl"); }
    void loadPair(const std::string &pairReg, const std::string &src) { loadPairFromCell(pairReg, src); }
    void storePair(const std::string &dst, const std::string &pairReg) { storePairToCell(dst, pairReg); }

    // HL = HL + DE (+ incoming carry if `carryIn`); carry flag = carry out. A plain add (no
    // carry-in) is the real `add hl, de`; a carry-in add has no single-instruction form on this
    // chip (ADC HL,DE is Z80-ED-prefixed, which SM83 doesn't have), so it runs through `a` a byte
    // at a time.
    void emitAddHLDE(bool carryIn);
    // HL = HL - DE (- incoming borrow if `borrowIn`); carry flag = borrow out, result in HL. No
    // SBC HL,DE exists on this chip at all (same ED-prefix gap), so every 16-bit subtract - not
    // just the carry-propagating ones - runs through `a`.
    void emitSubHLDE(bool borrowIn);
    // One word of a `<`/`<=`/`>`/`>=` comparison: HL and DE already hold this word's two operands
    // (sign-bit-flipped by the caller on the top word only). The lowest word's borrow decides the
    // whole comparison outright; a higher word must first check whether it's exactly equal (continue
    // to the next lower word) before trusting its own borrow, and the zero test's `or`/`cp` would
    // otherwise clobber the very borrow flag it needs afterward - so the borrow is captured into a
    // 0x00/0xFF byte in `c` first. `continueLabel` is unused (and may be empty) when `isLowest`.
    void emitWideCompareStep(bool isLowest, bool invert, const std::string &trueLabel, const std::string &falseLabel,
                              const std::string &continueLabel);

    std::vector<std::string> trailer_;

    // {RAM label, ROM copy label, byte count} for each initialized RAM global.
    std::vector<std::tuple<std::string, std::string, int>> ramInits_;
    std::map<std::string, std::string> perFileAsm_;

    int tempCounter_ = 0;
    int labelCounter_ = 0;
    int frameReserveBytes_ = 0;
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);

    void declareTemp(const std::string &lbl);
    void declareGlobal(const ir::Slot *slot);
    void emitGlobalData(const ir::Slot *slot, const std::string &lbl);
    bool placesInRam(const ir::Slot *slot) const { return !slot->isConst && slot->sourceName.find("__strlit") == std::string::npos; }
    void emitRamInit(bool always);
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

    void genFunctionEpilogue();

    static std::string label(const ir::Slot *slot) {
        if (slot->kind == ir::SlotKind::Global) return "g_" + slot->sourceName;
        if (slot->kind == ir::SlotKind::Param) {
            return "p_" + slot->ownerFunctionName + "_" + std::to_string(slot->paramIndex);
        }
        return slot->sourceName + "_" + std::to_string(slot->id);
    }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    std::string allocTemp() { return "t" + std::to_string(tempCounter_++); }
};

}  // namespace rcc
