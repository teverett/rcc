#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <sstream>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"
#include "M68kAssembler.h"

namespace rcc {

// Generates Motorola-syntax 68000 assembly (see M68kAssembler.h) for the IR built by
// IRBuilder. A whole-program image starts with a real reset vector table at address 0
// (initial SSP at vector 0, initial PC at vector 1): on a real 68000, chip-select/ROM
// decode at reset maps address 0, so the CPU's reset exception fetches the initial
// SSP/PC from there with no OS, boot ROM, or external loader involved.
//
// `int` is 32 bits (.L). D0 holds genExpr()'s result, D1 the other operand of a
// binary op, A0 a computed pointer for array/pointer dereference, A7 the real
// hardware stack pointer (used directly for push/pop and JSR/RTS).
//
// A6 is the frame pointer: LINK/UNLK give every call its own activation record, so
// locals/params are addressed A6-relative (see addr()) and recursion is safe.
//
// The 68000's only multiply is MULU.W/MULS.W (16x16->32), so a 32-bit `*` is built from
// three MULU.W partial products (emitMul32()); `/` and `%` are a bit-serial 32-bit
// divide (emitDivMod32()), since DIVS.W/DIVU.W only take a 16-bit divisor.
//
// `<<`/`>>` use the hardware variable-count shift (LSL.L, and ASR.L or LSR.L for `>>`
// by signedness).
//
// Comparisons use CMP.L + Bcc directly: the 68000's condition codes already encode
// signed comparisons correctly in hardware.
//
// Every Bcc/BRA uses the 16-bit-displacement form (+-32KB), ample for this project.
class M68kCodegen : public Backend, protected TextCodegenBase {
   public:
    // Sun2: no reset-vector table at address 0 (see generate()'s own comment) and a
    // JSR/RTS entry/exit instead of a reset exception and a self-looping halt.
    // Amiga: same JSR/RTS shape as Sun2 (AmigaDOS already hands a running process a valid
    // stack and enters the program's first hunk with a JSR of its own), but with no stack
    // pointer set up here - see generate()'s own comment.
    enum class Platform { Plain, Sun2, Amiga };

    explicit M68kCodegen(M68kCpu cpu = M68kCpu::M68000, Platform platform = Platform::Plain)
        : cpu_(cpu), platform_(platform) {}

    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override {
        if (platform_ == Platform::Sun2) return "68010-sun2";
        if (platform_ == Platform::Amiga) return "68000-amiga";
        return cpu_ == M68kCpu::M68010 ? "68010" : "68000";
    }
    std::string description() const override {
        if (platform_ == Platform::Sun2) return "Motorola 68010 (Sun-2)";
        if (platform_ == Platform::Amiga) return "Motorola 68000 (Amiga)";
        return cpu_ == M68kCpu::M68010 ? "Motorola 68010" : "Motorola 68000";
    }
    TypeWidths typeWidths() const override { return {1, 2, 4, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s68"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw"};
    }
    // `raw` is a whole-program flat binary; the others are relocatable object files.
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
    bool parsesOwnAsmSyntax() const override { return true; }
    std::optional<std::string> debugMapPreLink(const std::string &asmText,

                                                const std::string &sourcePath) const override;

   private:
    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);  // leaves the result in D0

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs);
    void emitCompare(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &branchIfTrue);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genIndex(const ir::Expr &e);         // slot[idx] read
    void genAddrOf(const ir::Expr &operand);  // &slot or &slot[idx]
    void genLocalArrayInit(const ir::Slot *slot);  // stores arrayInit into a Local's frame slots
    void genConvert(const ir::Expr &e);
    // new = old <op> rhs: old in D0, rhs in D1, leaves the un-narrowed result in D0
    // (see narrowD0To()). `type` is never wide here.
    // `rhsUnsigned` is an unsigned int-or-wider right operand the IR has already converted to
    // `type` (see compoundRhsUnsigned()) - '/' and '%' divide unsigned when either that or
    // `type` itself (once it's already int-rank-or-wider - a *narrower* unsigned type promotes
    // to plain signed `int` first, same as a signed one) says so.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               rank(e.rhs->lhs->type.base) >= rank(BaseType::Int);
    }
    // Shared tail for indexed CompoundAssign/CompoundDerefAssign; A0 must hold the
    // resolved address on entry and is preserved across evaluating e.rhs via the stack.
    void genCompoundThroughA0(const ir::Expr &e);

    // A `long long` result lives in D0(lo):D1(hi).
    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd);
    // 64-bit shift-and-add multiply.
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs);
    // Software 64-bit divide/modulo (DIVS.W's divisor is only 16 bits): bit-serial
    // shift/compare/subtract long division via a0 over a stack-resident scratch
    // block. Leaves the result in D0(lo):D1(hi).
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    // Negates the 64-bit value already in D0(lo):D1(hi), in place.
    void genNegate64();
    // 32-bit division: d1 = dividend, d0 = divisor on entry; d3 =
    // quotient, d2 = remainder on exit. Clobbers d0-d7; preserves a0.
    void emitDivMod32(bool isUnsigned);

    // Leaves slot[idxExpr]'s own effective address in `A0`.
    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);

    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > widthOfType(Type{BaseType::Int, false}); }
    // Number of doubling ("addl d0,d0") steps to scale an index by this element
    // width, or -1 when the width isn't a power of two (genIndexAddr() then scales
    // via a real multiply instead - see scaleIndexByWidth()).
    int elemDoublings(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            case 8: return 3;
            default: return -1;
        }
    }
    // Scales D0 (the index) by a struct element's non-power-of-two width.
    void scaleIndexByWidth(Type t) {
        emit("move.l", cat("#", widthOfType(t), ",d1"));
        emitMul32();
    }
    // D0 = D0 * D1 (low 32 bits of the product) from three MULU.W partial products:
    // lo(a)*lo(b) + ((hi(a)*lo(b) + lo(a)*hi(b)) << 16). Clobbers D2/D3.
    void emitMul32();
    // Loads a 32-bit constant into data register `reg` (MOVEQ when it fits).
    void emitLoadImm(int32_t v, const std::string &reg);

    // Loads a value of `type` from frame/absolute operand text `mem` into D0 (or
    // D0:D1 for a `long long`), sign/zero-extending per signedness. `highMem` is the
    // high dword's operand text for the wide case.
    void loadOperand(const std::string &mem, const std::string &highMem, Type type);
    void storeOperand(const std::string &mem, const std::string &highMem, Type type);
    // Re-extends D0 from its low widthOf(to) bytes, per `to`'s signedness.
    void narrowD0To(Type to);
    // Loads/stores D0 (or D0:D1) through the address already in A0. The wide case
    // advances A0 by 4 to reach the high word.
    void loadIndirect(Type type);
    void storeIndirect(Type type);

    // Globals and Functions get a name-based label; a Local/Param is addressed
    // relative to `a6` instead (see addr()).
    static std::string label(const ir::Slot *slot) { return "g_" + slot->sourceName; }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    // A Local/Param's frame-relative operand text, e.g. "-8(a6)"/"12(a6)",
    // optionally offset by `byteOffset` more bytes (a `long long`'s high dword).
    // `link a6,#-N` pushes the caller's a6, sets this call's a6 to it, then reserves
    // N bytes of locals below it. `Slot::frameOffset` already accounts for
    // width/alignment: a Param grows upward past the saved a6/return address, a
    // Local grows downward. A Local array is addressed from its lowest address,
    // element 0 (see ir::localLowOffset()), and `byteOffset` counts upward from
    // there, the same direction as a Global array's elements.
    std::string addr(const ir::Slot *slot, int byteOffset = 0) const {
        int disp;
        if (slot->kind == ir::SlotKind::Param) {
            disp = slot->frameOffset + paramBigEndianFixup(slot) + byteOffset;
        } else if (slot->arraySize > 0) {
            disp = byteOffset - ir::localLowOffset(*slot, typeWidths());
        } else {
            disp = -(ir::localOffsetDescendingWide(*slot, typeWidths()) + byteOffset);
        }
        return std::to_string(disp) + "(a6)";
    }

    // Operand text for `slot`, `byteOffset` bytes in: a Global uses its label, a
    // Local/Param uses addr().
    std::string operandOf(const ir::Slot *slot, int byteOffset = 0) const {
        if (slot->kind != ir::SlotKind::Global) return addr(slot, byteOffset);
        std::string lbl = label(slot);
        return byteOffset == 0 ? lbl : (lbl + "+" + std::to_string(byteOffset));
    }

    // On this big-endian target, a narrower-than-native-int param's real bytes sit
    // at the HIGH-address end of its reserved slot (e.g. a 4-byte push of 100 stores
    // 00 00 00 64), unlike little-endian i386. Nonzero only for char/short params.
    int paramBigEndianFixup(const ir::Slot *slot) const {
        int reserved = std::max(widthOfType(slot->type), widthOfType(Type{BaseType::Int, false}));
        return reserved - widthOfType(slot->type);
    }

    std::string allocTemp() { return "t" + std::to_string(tempCounter_++); }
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

    M68kCpu cpu_;
    Platform platform_;

    std::vector<std::string> trailer_;  // "label: dl v0, v1, ..." data lines, emitted once at the end
    std::map<std::string, std::string> perFileAsm_;

    int tempCounter_ = 0;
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
