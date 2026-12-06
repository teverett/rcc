#pragma once

#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "codegen/Codegen.h"
#include "ir/IR.h"

namespace rcc {

// Generates this project's WDC 65C816 assembly dialect (see W65816Assembler.h) for the IR built
// by IRBuilder. Modelled directly on M65C02Codegen.cpp (same software call-frame design, same
// fixed pseudo-register set, same bit-serial multiply/shift/divide), with one deliberate target-
// wide decision that changes nearly every routine's own shape:
//
// NATIVE MODE, ALWAYS: the entry sequence switches out of 6502-compatible emulation mode once,
// at startup (`clc` / `xce`), and sets the M and X status bits clear (`rep #0x30`) for a 16-bit
// accumulator and 16-bit X/Y - and never changes either again. Every C `int` (and every pointer)
// is a real 16-bit 65816 word handled by ONE instruction (one `lda`/`sta`/`adc`/`and`/...),
// unlike the 65C02 backend's byte-paired sequences for the same width. This is the one
// genuinely different strategy the 65816's variable-width registers allow (see this project's
// add-rcc-platform skill's own note on why a 65816 backend has to pick one) - no part of this
// backend's generated code ever runs with M or X set again, so hand-written `asm { }` inside a
// runtime routine that needs to toggle 8-bit mode for a hardware register (`sep #0x20` / ...)
// must restore it (`rep #0x20`) before returning into compiler-generated code.
//
// Because of that, `(d),Y` indirect-indexed addressing now moves a whole 16-bit value in one
// instruction too (Y=0 reads/writes both bytes at once), so loadIndirect()/storeIndirect() need
// no byte-pair loop either - see those functions' own comments.
//
// generate() returns a flat binary loaded and entered at kBaseAddress (the start of a LoROM
// cartridge's first bank - see W65816LinkerFactory.h and src/fileformat/snesrom/SnesRomFormat.h),
// halting in an infinite loop. JSR/RTS/PHA/PLA use the real hardware stack (bank 0, $0100-$01FF -
// the 65816's S register is 16-bit, but this backend never raises it above that page, so it's
// also compatible with a reset that starts in emulation mode's 8-bit stack); it is untouched by
// Local/Param storage.
//
// RECURSION / FRAMES: identical software-stack design to M65C02Codegen.h's own (sp/fp direct-
// page pseudo-registers, since the 65816 - like the 6502/65C02 - has no stack-relative
// *addressing mode this backend uses for arbitrary locals/params*; W65816Assembler.h's own
// stack-relative mode exists for hand-written asm, but adopting it for the compiler's own
// frames here would mean relocating the real S register under every call, which this backend
// doesn't do - see the header comment above for why that tradeoff was left for a future change).
// Frame layout, calling convention and the fp/sp roles are exactly M65C02Codegen.h's own: fp
// points at this call's saved-old-fp word; Param i sits above fp at fp + 2*(i+1); a Local sits
// below fp at fp - ir::localLowOffset(); the caller pushes arguments in reverse order, jsr's,
// then pops them.
//
// Globals live in WRAM, not ROM (code and read-only data do) - a `rambase`/`ram` reservation
// (see W65816Assembler.h), not a plain trailer data byte the way M65C02Codegen.h's are, since
// WRAM can't hold a compile-time initial value: declareGlobal() gives a global with a nonzero
// initializer a ROM-resident copy of that value too, and generate()'s WRAM-initializer routine
// (see emitRamInit()) copies it into the real WRAM cell once at startup, before `main` runs. A
// `const` global or a string literal's backing array needs no WRAM cell at all - it stays in
// ROM and is read directly by label, the same as M65C02Codegen.h's own globals always are.
//
// Every value lives in one of seven fixed WRAM pseudo-registers, each a plain compile-time
// equate (D register fixed at 0, so these addresses are also reachable via direct-page
// addressing, though this backend's own generated code always uses plain absolute addressing
// to reach them instead - see generate()'s own comment on why an equate, not a `ram`
// reservation, is the only way these can work at all): ptr (indirection target), ac (result), bc
// (other operand), cx (loop counter), dx (remainder/scratch), and sp/fp (above).
//
// No hardware multiply/divide (the 65816 doesn't add one): * is shift-and-add, / and % are
// repeated subtraction, exactly M65C02Codegen.h's own algorithms - just one native 16-bit
// instruction per step instead of two chained 8-bit ones. No variable-count shift instruction
// either: << and >> still loop one bit at a time.
//
// Signed comparisons use the same compare-via-subtraction-then-overflow-correction idiom
// M65C02Codegen.h documents (BVC/EOR #$80 after the final SBC).
//
// Conditional branches reach only ±127 bytes even on the 65816 (BRA/BEQ/... are still 2-byte
// relative branches) - easily exceeded by generated if/while bodies, so every branch here is
// still a short branch to an immediately-following label plus an unconditional full-range JMP
// (safeBranch()). BRL (±32KB relative) would reach further than JMP ever needs to for a single-
// bank program, so this backend doesn't use it for ordinary control flow.
//
// SINGLE BANK ONLY: this backend keeps the whole program - code, globals, the software call
// stack and the hardware stack - inside one 64KB bank (LoROM bank 0, mapped at $8000-$FFFF; see
// W65816LinkerFactory.h). It never emits JSL/JML/absolute-long addressing for its own compiled
// code: every address a C program computes is a plain 16-bit offset within that one bank, the
// same flat-binary model every other 6502-family backend here uses. A C program whose compiled
// size needs more than one LoROM bank - multi-bank overlays, calling across banks - is out of
// scope for this backend (see docs/known-bugs.md); W65816Assembler.h's absolute-long/JML/JSL
// support exists for hand-written `asm { }` and the SNES runtime library's own bank-crossing
// needs (reading a ROM bank other than the one currently mapped), not for this codegen's own use.
class W65816Codegen : public Backend, protected TextCodegenBase {
   public:
    std::string generate(const ir::Program &prog, bool objectMode = false) override;
    std::string name() const override { return "w65816"; }
    std::string description() const override { return "WDC 65C816"; }
    TypeWidths typeWidths() const override { return {1, 2, 2, 4, 8, 8, 0, 0, 0, true}; }
    std::string sourceExtension() const override { return ".s816"; }
    std::vector<std::string> assembledFormats() const override {
        return {"raw", "coff", "elf", "macho", "aout", "objraw", "snesrom"};
    }
    bool isObjectFormat(const std::string &format) const override { return format != "raw" && format != "asm" && format != "snesrom"; }
    std::map<std::string, std::string> perFileAsm() const override;
    std::optional<std::string> assembleInProcess(const std::string &asmText,
                                                  const std::string &format) const override;
    std::optional<std::string> debugMap(const std::string &asmText, const std::string &format,
                                         const std::string &sourcePath) const override;
    void setDebugMapEnabled(bool enabled) override { debugMapEnabled_ = enabled; }
    std::optional<std::string> debugMapPreLink(const std::string &asmText,
                                                const std::string &sourcePath) const override;

   private:
    int widthOfType(Type t) const { return rcc::widthOf(t, typeWidths()); }
    bool isWide(Type t) const { return widthOfType(t) > 2; }
    int wordCountOf(Type t) const { return widthOfType(t) / 2; }
    int elemShift(Type t) const {
        switch (widthOfType(t)) {
            case 1: return 0;
            case 2: return 1;
            case 4: return 2;
            case 8: return 3;
            default: return -1;
        }
    }

    void genFunction(const ir::FunctionBody &fn);
    void genStmt(const ir::Stmt &s);
    void genExpr(const ir::Expr &e);

    void genBinary(const ir::Expr &e);
    void genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned);
    void emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool isUnsigned, bool invert);
    void emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual);
    void genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs);
    void genLogicalNot(const ir::Expr &rhs);
    void testTruthy(const ir::Expr &e);
    void genMul(const ir::Expr &lhs, const ir::Expr &rhs);
    void genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned);
    void genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned);
    void genMulCore();
    void genDivModCore(bool wantRemainder, bool isUnsigned);
    void genShiftCore(bool isLeft, bool isUnsigned);
    void genIndex(const ir::Expr &e);
    void genAddrOf(const ir::Expr &operand);
    void genConvert(const ir::Expr &e);
    // `rhsUnsigned` is an unsigned int-or-wider right operand the IR has already converted to
    // `type` (see compoundRhsUnsigned()) - '/' and '%' divide unsigned when either that or
    // `type` itself (once it's already int-rank-or-wider - a *narrower* unsigned type promotes
    // to plain signed `int` first, same as a signed one) says so.
    void genCompoundOp(const std::string &op, Type type, bool rhsUnsigned);
    bool compoundRhsUnsigned(const ir::Expr &e) const {
        return e.rhs && e.rhs->kind == ir::ExprKind::Convert && e.rhs->lhs && e.rhs->lhs->type.isUnsigned &&
               rank(e.rhs->lhs->type.base) >= rank(BaseType::Int);
    }
    void genCompoundThroughPtr(const ir::Expr &e);
    void narrowAcTo(Type to);

    // long/long long ("wide") values: three more fixed zero-page buffers, wac/wbc/wtmp/wtmp2,
    // each 8 bytes (4 native words), little-endian word order. Handled WORD at a time (not byte
    // at a time, unlike M65C02Codegen.h's own wide routines) - half as many steps for the same
    // width, since each word-sized step is already one native ADC/AND/ASL/... instruction.
    void pushWide(const char *base, int nwords);
    void popWide(const char *base, int nwords);
    void copyWide(const char *dst, const char *src, int nwords);
    void negateWideBuffer(const char *buf, int nwords);

    void genWideLoad(const ir::Slot *slot, int words);
    void genWideLoadLiteral(long value, int words);
    void genWideStore(const ir::Slot *slot, int words);
    void genWideLoadAtPtr(int words);
    void genWideStoreAtPtr(int words);
    void loadOperandAtPtr(Type type);
    void storeOperandAtPtr(Type type);

    void genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words);
    void genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words);
    void genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned, int words);
    void genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words);
    void genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned, int words);
    void emitWideLessCompare(const ir::Expr &a, const ir::Expr &b, bool isUnsigned, int words, bool invert);
    void emitWideEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, int words, bool wantEqual);
    void genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words);

    void genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr);
    void slotAddrToPtr(const ir::Slot *slot);
    void loadSlotToAc(const ir::Slot *slot);
    void storeAcToSlot(const ir::Slot *slot);

    void genLocalArrayInit(const ir::Slot *slot);
    void loadArrayElemToAc(const ir::ArrayInitElem &e);

    void emitEpilogue();

    // 16-bit dstReg = srcReg + disp, one native `adc`/`sta` pair (plus the literal's own byte
    // count) instead of M65C02Codegen.h's four-instruction byte-paired version.
    void addConst16(const std::string &dstReg, const std::string &srcReg, int disp);
    void add16(const std::string &dst, const std::string &a, const std::string &b);
    void sub16(const std::string &dst, const std::string &a, const std::string &b);
    // Reads/writes a full 16-bit value through zpPtr's (d),Y indirect addressing in ONE
    // instruction (Y=0): the 65816's native 16-bit accumulator moves both bytes at once, unlike
    // the 65C02 backend's Y=0-then-Y=1 two-step loadIndirect()/storeIndirect().
    void loadIndirect(const std::string &zpPtr, const std::string &dstReg);
    void storeIndirect(const std::string &zpPtr, const std::string &srcReg);

    // One-byte memory accesses (char load/store), narrowed via a `sep #0x20`/`rep #0x20`
    // bracket so they touch only the one addressed byte - see W65816Codegen.cpp's own comment
    // on why that matters for both adjacent-global correctness and hardware-register side
    // effects. `charExtendAc()` re-derives ac's high byte from its low byte's sign bit (or
    // zeroes it) after any 16-bit load that left ac's low byte as the only meaningful part.
    void loadByteToAc(const std::string &src, bool isUnsigned);
    void storeAcByte(const std::string &dest);
    void charExtendAc(bool isUnsigned);

    void safeBranch(const std::string &branchMnemonic, const std::string &targetIfTaken,
                     const std::string &targetIfNot);

    void copy16(const std::string &dst, const std::string &src);
    // Zeroes a direct-page pseudo-register (ac/bc/cx/dx, never ptr) in one native 16-bit `stz`.
    void zeroZp(const std::string &lbl);
    void inc16(const std::string &lbl);

    static std::string label(const ir::Slot *slot) {
        if (slot->kind == ir::SlotKind::Global) return "g_" + slot->sourceName;
        if (slot->kind == ir::SlotKind::Param) {
            return "p_" + slot->ownerFunctionName + "_" + std::to_string(slot->paramIndex);
        }
        return slot->sourceName + "_" + std::to_string(slot->id);
    }
    static std::string label(const ir::Function *fn) { return "fn_" + fn->sourceName; }

    static std::string placementLine(long address) {
        return "times (" + std::to_string(address) + "-($-$$)) db 0";
    }
    void declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values, Type elemType);
    std::string arrayElemText(const ir::ArrayInitElem &e);

    // WRAM-resident globals: see W65816Codegen.cpp's own comment above declareGlobal().
    bool globalPlacesInRam(const ir::Slot *slot) const;
    void emitGlobalData(const ir::Slot *slot, const std::string &lbl);
    void declareGlobal(const ir::Slot *slot);
    // Emits this object's `__w65816_ram_init` routine from ramInits_ (always, when `always`, even
    // with nothing to copy - needed so non-object/raw mode's own `_start` can unconditionally
    // `jsr` it; object mode only emits it when at least one global needs copying, since an
    // object that never defines it is simply never `jsr`'d by the linker's entry sequence - see
    // W65816LinkerFactory.cpp).
    void emitRamInit(bool always);
    // (ram label, rom label, byte count) per initialized WRAM global, queued by declareGlobal()
    // and consumed by emitRamInit().
    std::vector<std::tuple<std::string, std::string, int>> ramInits_;
    std::string newLabel() { return "L" + std::to_string(labelCounter_++); }
    std::string irLabel(int id) {
        auto it = irLabels_.find(id);
        if (it != irLabels_.end()) return it->second;
        std::string name = newLabel();
        irLabels_[id] = name;
        return name;
    }

    std::vector<std::string> trailer_;
    std::map<std::string, std::string> perFileAsm_;

    int labelCounter_ = 0;
    std::vector<std::pair<std::string, std::string>> loopLabels_;
    std::map<int, std::string> irLabels_;

    int lastDebugLine_ = 0;
    bool debugMapEnabled_ = false;
    std::vector<std::pair<std::string, bool>> debugSymbols_;
    void emitSourceLine(int line);
};

// The label every W65816Codegen-compiled object uses for its own WRAM-initializer routine (see
// W65816Codegen.cpp's declareGlobal()/emitRamInit()). W65816LinkerFactory.cpp renames each
// linked object's own copy of this label and calls every one that is actually defined, from the
// entry sequence, before `main` runs - mirroring Z80CartridgeLinker.cpp's identical mechanism.
const char *w65816RamInitLabel();

}  // namespace rcc
