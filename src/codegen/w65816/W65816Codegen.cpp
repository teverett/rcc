#include "W65816Codegen.h"

#include <algorithm>
#include <tuple>
#include <cstdint>
#include <stdexcept>

#include "W65816Assembler.h"
#include "fileformat/FileFormat.h"

namespace rcc {

namespace {
[[noreturn]] void err(int line, const std::string &msg) {
    throw std::runtime_error("line " + std::to_string(line) + ": " + msg);
}

// Start of a LoROM cartridge's first bank - see W65816Assembler.h's own kW65816BaseAddress.
constexpr uint32_t kBaseAddress = kW65816BaseAddress;

// The software call-frame stack's initial top, and the real hardware stack pointer (S)'s initial
// value - both inside the one 8KB window of bank 0 ($0000-$1FFF) that LoROM hardwires to mirror
// the console's real WRAM (see W65816Codegen.h's own "SINGLE BANK ONLY" comment and
// W65816LinkerFactory.h). S is explicitly set here because the 65816 leaves its low byte
// *undefined* across reset (only the high byte is forced to $01, by emulation mode) - every other
// 6502-family backend here can skip this because their own reset doesn't carry that caveat.
constexpr uint32_t kFrameStackTop = 0x1FFE;
constexpr uint32_t kHardwareStackTop = 0x01FF;

// REP/SEP mask bits this backend ever uses: bit 5 is M (accumulator width), bit 4 is X (index
// register width). `rep 0x30` (clearing both) is this backend's one-time entry into "16-bit A/X/Y
// forever" (see W65816Codegen.h); `sep 0x20`/`rep 0x20` bracket the one-byte memory access a char
// load/store needs (see loadByteToAc()/storeAcByte() below) without ever touching X's width.
constexpr int kRepSepBothM16 = 0x30;
constexpr int kMFlag = 0x20;

// This object's own copy-ROM-initializers-into-WRAM routine (see declareGlobal()/emitRamInit()).
// Every W65816Codegen-compiled object that defines at least one non-zero-initialized global gets
// one; W65816LinkerFactory.cpp renames each per object and calls every one that exists from the
// entry sequence, before `main` runs - the exact mechanism Z80CartridgeLinker.cpp already uses
// for z80-sms/coleco/msx (see that file's own comment).
const char *kRamInitLabel = "__w65816_ram_init";

}  // namespace

const char *w65816RamInitLabel() { return kRamInitLabel; }

std::string W65816Codegen::arrayElemText(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) return std::to_string(e.value);
    return e.slot ? label(e.slot) : label(e.func);
}

void W65816Codegen::declareArray(const std::string &lbl, const std::vector<ir::ArrayInitElem> &values,
                                  Type elemType) {
    if (values.empty()) return;
    int w = widthOfType(elemType);
    bool first = true;
    auto appendTrailer = [&](const std::string &text) {
        trailer_.push_back((first ? lbl + ": " : "") + text);
        first = false;
    };
    for (const auto &e : values) {
        if (w == 1) {
            appendTrailer("db " + std::to_string(static_cast<int>(static_cast<uint8_t>(e.value))));
        } else if (w == 2) {
            std::string text = arrayElemText(e);
            appendTrailer("dblo " + text);
            trailer_.push_back("dbhi " + text);
        } else {
            auto uv = static_cast<unsigned long>(e.value);
            for (int b = 0; b < w; b++) {
                appendTrailer("db " + std::to_string(static_cast<int>((uv >> (8 * b)) & 0xFF)));
            }
        }
    }
}

void W65816Codegen::copy16(const std::string &dst, const std::string &src) {
    emit("lda", src);
    emit("sta", dst);
}

void W65816Codegen::zeroZp(const std::string &lbl) { emit("stz", lbl); }

namespace {
std::string wordAt(const char *base, int i) {
    return i == 0 ? base : (std::string(base) + "+" + std::to_string(2 * i));
}
}  // namespace

void W65816Codegen::pushWide(const char *base, int nwords) {
    for (int i = 0; i < nwords; i++) {
        emit("lda", wordAt(base, i));
        emit("pha");
    }
}

void W65816Codegen::popWide(const char *base, int nwords) {
    for (int i = nwords - 1; i >= 0; i--) {
        emit("pla");
        emit("sta", wordAt(base, i));
    }
}

void W65816Codegen::copyWide(const char *dst, const char *src, int nwords) {
    for (int i = 0; i < nwords; i++) {
        emit("lda", wordAt(src, i));
        emit("sta", wordAt(dst, i));
    }
}

void W65816Codegen::negateWideBuffer(const char *buf, int nwords) {
    for (int i = 0; i < nwords; i++) {
        emit("lda", wordAt(buf, i));
        emit("eori", 0xFFFF);
        emit("sta", wordAt(buf, i));
    }
    emit("clc");
    emit("lda", wordAt(buf, 0));
    emit("adci", 1);
    emit("sta", wordAt(buf, 0));
    for (int i = 1; i < nwords; i++) {
        emit("lda", wordAt(buf, i));
        emit("adci", 0);
        emit("sta", wordAt(buf, i));
    }
}

void W65816Codegen::safeBranch(const std::string &branchMnemonic, const std::string &targetIfTaken,
                               const std::string &targetIfNot) {
    std::string Lnear = newLabel();
    emit(branchMnemonic, Lnear);
    emit("jmp", targetIfNot);
    emitLabel(Lnear);
    emit("jmp", targetIfTaken);
}

void W65816Codegen::inc16(const std::string &lbl) {
    emit("inc", lbl);
}

void W65816Codegen::addConst16(const std::string &dstReg, const std::string &srcReg, int disp) {
    if (disp == 0) {
        copy16(dstReg, srcReg);
        return;
    }
    emit("lda", srcReg);
    emit("clc");
    emit("adci", disp);
    emit("sta", dstReg);
}

void W65816Codegen::add16(const std::string &dst, const std::string &a, const std::string &b) {
    emit("clc");
    emit("lda", a);
    emit("adc", b);
    emit("sta", dst);
}

void W65816Codegen::sub16(const std::string &dst, const std::string &a, const std::string &b) {
    emit("sec");
    emit("lda", a);
    emit("sbc", b);
    emit("sta", dst);
}

// A whole 16-bit value moves through `(d),Y` in one instruction (Y=0): the native accumulator
// reads/writes both bytes at once, unlike M65C02Codegen.cpp's own byte-paired Y=0-then-Y=1 loop.
void W65816Codegen::loadIndirect(const std::string &zpPtr, const std::string &dstReg) {
    emit("ldyi", 0);
    emit("lda", "(" + zpPtr + "), y");
    emit("sta", dstReg);
}

void W65816Codegen::storeIndirect(const std::string &zpPtr, const std::string &srcReg) {
    emit("ldyi", 0);
    emit("lda", srcReg);
    emit("sta", "(" + zpPtr + "), y");
}

// Reads exactly one byte of `src` into ac, sign/zero-extended. The read itself runs with the
// accumulator narrowed to 8 bits (`sep #0x20` / `rep #0x20`) so it never also touches the byte
// after `src` - correctness-critical when `src` is a hardware register (many SNES registers at
// $2100-$437F have read side effects, e.g. $2139/$213A's VRAM read pointer), and merely tidy
// otherwise. `rep #0x20` leaves X's own width alone (only bit 5, M, is ever touched here).
void W65816Codegen::loadByteToAc(const std::string &src, bool isUnsigned) {
    emit("sep", kMFlag);
    emit("lda", src);
    emit("sta", "ac");
    emit("rep", kMFlag);
    // ac's high byte is still whatever it held before this 8-bit load (the hidden accumulator
    // half isn't touched by an 8-bit transfer) - charExtendAc() below replaces it unconditionally,
    // so that stale value never survives.
    charExtendAc(isUnsigned);
}

// Writes exactly ac's low byte to `dest`, leaving the byte after it untouched - the correctness-
// critical counterpart of loadByteToAc(): a native 16-bit `sta` would otherwise overwrite that
// next byte too (the adjacent global, struct field, array element, or hardware register).
void W65816Codegen::storeAcByte(const std::string &dest) {
    emit("sep", kMFlag);
    emit("lda", "ac");
    emit("sta", dest);
    emit("rep", kMFlag);
}

// ac's low byte is correct; this fixes up its high byte to match `char`'s signedness. Shared by
// every char-load site (loadByteToAc(), loadSlotToAc(), genIndex(), loadOperandAtPtr(),
// genConvert()'s narrowing path) instead of each repeating the same sequence inline the way
// M65C02Codegen.cpp's sibling functions each do (that backend's byte-at-a-time registers made
// the sequence cheap enough to not bother factoring out; this one's single 16-bit `and`/`ora`
// make it short enough that factoring it out doesn't cost anything either, so it's done once).
void W65816Codegen::charExtendAc(bool isUnsigned) {
    emit("lda", "ac");
    emit("andi", 0x00FF);
    emit("sta", "ac");
    if (isUnsigned) return;
    emit("lda", "ac");
    emit("andi", 0x0080);
    std::string Ldone = newLabel();
    emit("beq", Ldone);
    emit("lda", "ac");
    emit("orai", 0xFF00);
    emit("sta", "ac");
    emitLabel(Ldone);
}

void W65816Codegen::slotAddrToPtr(const ir::Slot *slot) {
    if (slot->kind == ir::SlotKind::Param) {
        addConst16("ptr", "fp", slot->frameOffset - 2 * widthOfType(Type{BaseType::Int, false}) + 2);
    } else {
        addConst16("ptr", "fp", -ir::localLowOffset(*slot, typeWidths()));
    }
}

void W65816Codegen::loadSlotToAc(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    if (w == 1) {
        if (slot->kind == ir::SlotKind::Global) {
            loadByteToAc(label(slot), slot->type.isUnsigned);
        } else {
            slotAddrToPtr(slot);
            emit("ldyi", 0);
            loadByteToAc("(ptr), y", slot->type.isUnsigned);
        }
        return;
    }
    if (slot->kind == ir::SlotKind::Global) {
        copy16("ac", label(slot));
        return;
    }
    slotAddrToPtr(slot);
    loadIndirect("ptr", "ac");
}

void W65816Codegen::storeAcToSlot(const ir::Slot *slot) {
    if (widthOfType(slot->type) == 1) {
        if (slot->kind == ir::SlotKind::Global) {
            storeAcByte(label(slot));
        } else {
            slotAddrToPtr(slot);
            emit("ldyi", 0);
            storeAcByte("(ptr), y");
        }
        return;
    }
    if (slot->kind == ir::SlotKind::Global) {
        copy16(label(slot), "ac");
        return;
    }
    slotAddrToPtr(slot);
    storeIndirect("ptr", "ac");
}

void W65816Codegen::genWideLoad(const ir::Slot *slot, int words) {
    if (slot->kind == ir::SlotKind::Global) {
        std::string lbl = label(slot);
        for (int i = 0; i < words; i++) {
            emit("lda", i == 0 ? lbl : lbl + "+" + std::to_string(2 * i));
            emit("sta", wordAt("wac", i));
        }
        return;
    }
    slotAddrToPtr(slot);
    genWideLoadAtPtr(words);
}

void W65816Codegen::genWideLoadLiteral(long value, int words) {
    auto uv = static_cast<unsigned long>(value);
    for (int i = 0; i < words; i++) {
        emit("ldai", (uv >> (16 * i)) & 0xFFFF);
        emit("sta", wordAt("wac", i));
    }
}

void W65816Codegen::genWideStore(const ir::Slot *slot, int words) {
    if (slot->kind == ir::SlotKind::Global) {
        std::string lbl = label(slot);
        for (int i = 0; i < words; i++) {
            emit("lda", wordAt("wac", i));
            emit("sta", i == 0 ? lbl : lbl + "+" + std::to_string(2 * i));
        }
        return;
    }
    slotAddrToPtr(slot);
    genWideStoreAtPtr(words);
}

void W65816Codegen::genWideLoadAtPtr(int words) {
    for (int i = 0; i < words; i++) {
        emit("ldyi", 2 * i);
        emit("lda", "(ptr), y");
        emit("sta", wordAt("wac", i));
    }
}

void W65816Codegen::genWideStoreAtPtr(int words) {
    for (int i = 0; i < words; i++) {
        emit("ldyi", 2 * i);
        emit("lda", wordAt("wac", i));
        emit("sta", "(ptr), y");
    }
}

void W65816Codegen::loadOperandAtPtr(Type type) {
    int w = widthOfType(type);
    if (w > 2) {
        genWideLoadAtPtr(wordCountOf(type));
        return;
    }
    if (w == 1) {
        emit("ldyi", 0);
        loadByteToAc("(ptr), y", type.isUnsigned);
        return;
    }
    emit("ldyi", 0);
    emit("lda", "(ptr), y");
    emit("sta", "ac");
}

void W65816Codegen::storeOperandAtPtr(Type type) {
    int w = widthOfType(type);
    if (w > 2) {
        genWideStoreAtPtr(wordCountOf(type));
        return;
    }
    if (w == 1) {
        emit("ldyi", 0);
        storeAcByte("(ptr), y");
        return;
    }
    emit("ldyi", 0);
    emit("lda", "ac");
    emit("sta", "(ptr), y");
}

void W65816Codegen::narrowAcTo(Type to) {
    if (widthOfType(to) != 1) return;
    charExtendAc(to.isUnsigned);
}

void W65816Codegen::genCompoundOp(const std::string &op, Type type, bool rhsUnsigned) {
    bool isUnsigned = type.isUnsigned;
    if (op == "+") {
        emit("clc");
        emit("lda", "ac");
        emit("adc", "bc");
        emit("sta", "ac");
        return;
    }
    if (op == "-") {
        emit("sec");
        emit("lda", "ac");
        emit("sbc", "bc");
        emit("sta", "ac");
        return;
    }
    if (op == "*") {
        copy16("dx", "ac");
        genMulCore();
        return;
    }
    if (op == "/" || op == "%") {
        // `type` itself only forces unsigned division when it's already int-rank-or-wider - a
        // *narrower* unsigned type promotes to plain signed `int` first, same as a signed one,
        // so the plain `isUnsigned` above would wrongly force this one unsigned too -
        // `rhsUnsigned` accounts for the other operand the same way.
        copy16("dx", "ac");
        genDivModCore(op == "%", (isUnsigned && rank(type.base) >= rank(BaseType::Int)) || rhsUnsigned);
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        const char *insn = (op == "&") ? "and" : (op == "|") ? "ora" : "eor";
        emit("lda", "ac");
        emit(insn, "bc");
        emit("sta", "ac");
        return;
    }
    emit("lda", "bc");
    emit("sta", "cx");
    genShiftCore(op == "<<", isUnsigned);
}

void W65816Codegen::genCompoundThroughPtr(const ir::Expr &e) {
    emit("lda", "ptr");
    emit("pha");
    genExpr(*e.rhs);
    copy16("bc", "ac");
    emit("pla");
    emit("sta", "ptr");
    loadOperandAtPtr(e.type);
    if (e.yieldOld) {
        emit("lda", "ac");
        emit("pha");
    }
    emit("lda", "ptr");
    emit("pha");
    genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
    narrowAcTo(e.type);
    emit("pla");
    emit("sta", "ptr");
    storeOperandAtPtr(e.type);
    if (e.yieldOld) {
        emit("pla");
        emit("sta", "ac");
    }
}

void W65816Codegen::loadArrayElemToAc(const ir::ArrayInitElem &e) {
    if (!e.isSymbol) {
        emit("ldai", static_cast<uint16_t>(e.value));
        emit("sta", "ac");
        return;
    }
    std::string lbl = e.slot ? label(e.slot) : label(e.func);
    emit("ldai", lbl);
    emit("sta", "ac");
}

void W65816Codegen::genLocalArrayInit(const ir::Slot *slot) {
    int w = widthOfType(slot->type);
    for (size_t i = 0; i < slot->arrayInit.size(); i++) {
        const ir::ArrayInitElem &elem = slot->arrayInit[i];
        addConst16("ptr", "fp", -ir::localLowOffset(*slot, typeWidths()) + w * static_cast<int>(i));
        if (w <= 2) {
            loadArrayElemToAc(elem);
            if (w == 1) {
                emit("ldyi", 0);
                storeAcByte("(ptr), y");
            } else {
                storeIndirect("ptr", "ac");
            }
        } else {
            auto uv = static_cast<unsigned long>(elem.value);
            for (int b = 0; b < w; b += 2) {
                emit("ldai", static_cast<uint16_t>((uv >> (8 * b)) & 0xFFFF));
                emit("ldyi", b);
                emit("sta", "(ptr), y");
            }
        }
    }
}

void W65816Codegen::emitEpilogue() {
    loadIndirect("fp", "ptr");
    addConst16("sp", "fp", 2);
    copy16("fp", "ptr");
}

// --- WRAM-resident globals (declareGlobal()/emitGlobalData()/emitRamInit()) ---------------------
//
// A `const` global or a string-literal's backing array is read-only, so it stays in ROM and is
// read directly by label - no WRAM copy needed (mirrors Z80Codegen.cpp's identical `isConst`/
// `__strlit` exclusion). Every other global gets a `ram` reservation (see W65816Assembler.h); one
// with a nonzero initializer also gets a ROM-resident copy of that initial value and an entry in
// ramInits_, copied into its `ram` cell once at startup by emitRamInit()'s routine, via MVN (one
// instruction moves the whole range, regardless of size, since source and destination are
// always the one bank this backend ever addresses - see W65816Codegen.h's "SINGLE BANK ONLY").
//
// A global with no initializer (or an all-zero one) gets no ROM copy and is NOT explicitly
// zeroed at startup - WRAM's power-on contents are not guaranteed zero on real hardware. This is
// the same simplification every other RAM-based cartridge target in this codebase already makes
// (z80-sms/coleco/msx, avr, stm8, pic16/pic18); see docs/known-bugs.md.
bool W65816Codegen::globalPlacesInRam(const ir::Slot *slot) const {
    return !slot->isConst && slot->sourceName.find("__strlit") == std::string::npos;
}

void W65816Codegen::emitGlobalData(const ir::Slot *slot, const std::string &lbl) {
    if (isAggregateValue(slot->type)) {
        // No struct/union initializer exists in this subset, so this
        // (whether a single aggregate or an array of them - checked
        // ahead of the plain-array branch below, since arraySize > 0
        // means an element count here, not a scalar array of
        // slot->type) is always zero-filled.
        int count = std::max(slot->arraySize, 1) * slot->type.structSize;
        declareArray(lbl, std::vector<ir::ArrayInitElem>(count), Type{BaseType::Char, false});
        return;
    }
    if (slot->arraySize > 0) {
        declareArray(lbl, slot->arrayInit, slot->type);
        return;
    }
    long v = slot->hasInit ? slot->initValue : 0;
    auto uv = static_cast<unsigned long>(v);
    int w = widthOfType(slot->type);
    trailer_.push_back(lbl + ": db " + std::to_string(uv & 0xFF) + "  ; " + slot->sourceName);
    for (int i = 1; i < w; i++) trailer_.push_back("db " + std::to_string((uv >> (8 * i)) & 0xFF));
}

void W65816Codegen::declareGlobal(const ir::Slot *slot) {
    const std::string lbl = label(slot);
    if (!globalPlacesInRam(slot)) {
        emitGlobalData(slot, lbl);
        return;
    }
    int count = slot->arraySize > 0 ? slot->arraySize : 1;
    int bytes = std::max(1, count * widthOfType(slot->type));
    bool initialized = slot->arraySize > 0
                            ? std::any_of(slot->arrayInit.begin(), slot->arrayInit.end(),
                                          [](const ir::ArrayInitElem &e) { return e.isSymbol || e.value != 0; })
                            : !isAggregateValue(slot->type) && slot->hasInit && slot->initValue != 0;
    if (initialized) {
        emitGlobalData(slot, lbl + "__rom");
        ramInits_.emplace_back(lbl, lbl + "__rom", bytes);
    }
    trailer_.push_back(lbl + ": ram " + std::to_string(bytes) + "  ; " + slot->sourceName);
}

void W65816Codegen::emitRamInit(bool always) {
    if (ramInits_.empty() && !always) return;
    emitLabel(kRamInitLabel);
    for (const auto &[ram, rom, bytes] : ramInits_) {
        emit("ldai", bytes - 1);
        emit("ldxi", rom);
        emit("ldyi", ram);
        emit("mvn", "0, 0");
    }
    emit("rts");
    emitRaw("");
}

std::string W65816Codegen::generate(const ir::Program &prog, bool objectMode) {
    const ir::Function *mainFn = nullptr;
    for (const auto &fn : prog.functions) {
        if (fn->sourceName == "main") mainFn = fn.get();
    }
    emitRaw("org " + std::to_string(objectMode ? 0 : kBaseAddress));
    emitRaw("");
    // The pseudo-registers are fixed WRAM addresses, the same in every object - a plain compile-
    // time equate, exactly like M65C02Codegen.cpp's own zero-page pseudo-registers, needs no
    // linker involvement at all (direct-page addressing can only ever take a constant operand -
    // see W65816Assembler.cpp's own emitDp() - so these could never be WRAM `ram` reservations
    // placed by the linker the way the globals below are; only a value fixed at compile time
    // works for an address this backend's own instructions embed directly). Values match
    // W65816LinkerFactory.cpp's own entry sequence exactly.
    emitEquate("ptr", 0);
    emitEquate("ac", 2);
    emitEquate("bc", 4);
    emitEquate("cx", 6);
    emitEquate("dx", 8);
    emitEquate("sp", 10);
    emitEquate("fp", 12);
    emitEquate("wac", 14);
    emitEquate("wbc", 22);
    emitEquate("wtmp", 30);
    emitEquate("wtmp2", 38);
    emitRaw("");
    // `rambase` must come before every `ram` line in this object: the globals below. In object
    // mode it stays 0 (object-relative; the linker's own `dataBaseAddress` - see
    // W65816LinkerFactory.cpp - places the real WRAM region right after the pseudo-registers
    // above). In non-object/raw mode there is no linker to add that offset, so this backend adds
    // it itself.
    emitRaw("rambase " + std::to_string(objectMode ? 0 : kW65816PseudoRegisterBytes));
    if (!objectMode) {
        emitLabel("_start");
        // See kFrameStackTop/kHardwareStackTop's own comment on why S needs an explicit value.
        emit("clc");
        emit("xce");
        emit("ldai", kHardwareStackTop);
        emit("tcs");
        emit("rep", kRepSepBothM16);
        emit("ldai", kFrameStackTop);
        emit("sta", "sp");
        emit("stz", "fp");
        emit("jsr", kRamInitLabel);
        emit("jsr", label(mainFn));
        emit("lda", "ac");
        emitLabel("halt");
        emit("jmp", "halt");
        emitRaw("");
    }

    std::vector<std::tuple<std::string, size_t, size_t>> codeRanges;
    std::vector<std::tuple<std::string, size_t, size_t>> trailerRanges;

    for (const auto &fb : prog.functionBodies) {
        size_t fCodeStart = static_cast<size_t>(code_.tellp());
        genFunction(fb);
        codeRanges.push_back({fb.func->sourceFile, fCodeStart, static_cast<size_t>(code_.tellp())});
    }

    for (const auto &slot : prog.slots) {
        if (slot->kind != ir::SlotKind::Global) continue;
        if (slot->isExternal) continue;
        if (debugMapEnabled_) debugSymbols_.push_back({label(slot.get()), /*isFunc=*/false});
        size_t gTrailerStart = trailer_.size();
        if (slot->hasAddress) trailer_.push_back(placementLine(slot->address));
        declareGlobal(slot.get());
        trailerRanges.push_back({slot->sourceFile, gTrailerStart, trailer_.size()});
    }
    emitRamInit(!objectMode);

    std::string codeStr = code_.str();
    perFileAsm_.clear();
    for (const auto &[file, s, e] : codeRanges) perFileAsm_[file] += codeStr.substr(s, e - s);
    for (const auto &[file, s, e] : trailerRanges) {
        for (size_t i = s; i < e; i++) perFileAsm_[file] += trailer_[i] + "\n";
    }

    std::ostringstream out;
    out << code_.str();
    for (const auto &line : trailer_) out << line << "\n";
    return out.str();
}

std::map<std::string, std::string> W65816Codegen::perFileAsm() const { return perFileAsm_; }

void W65816Codegen::genFunction(const ir::FunctionBody &fn) {
    lastDebugLine_ = 0;
    if (debugMapEnabled_) debugSymbols_.push_back({label(fn.func), /*isFunc=*/true});
    if (fn.func->hasAddress) emitRaw(placementLine(fn.func->address));
    emitLabel(label(fn.func));
    addConst16("ptr", "sp", -2);
    storeIndirect("ptr", "fp");
    copy16("fp", "ptr");
    addConst16("sp", "fp", -fn.func->frameSize);
    genStmt(*fn.body);
    emitEpilogue();
    emit("rts");
    emitRaw("");
}

void W65816Codegen::genStmt(const ir::Stmt &s) {
    emitSourceLine(s.line);
    switch (s.kind) {
        case ir::StmtKind::Block: {
            for (const auto &child : s.body) genStmt(*child);
            return;
        }
        case ir::StmtKind::If: {
            genExpr(*s.cond);
            testTruthy(*s.cond);
            std::string Lthen = newLabel();
            std::string Lelse = s.elseStmt ? newLabel() : "";
            std::string Ldone = newLabel();
            safeBranch("beq", s.elseStmt ? Lelse : Ldone, Lthen);
            emitLabel(Lthen);
            genStmt(*s.thenStmt);
            emit("jmp", Ldone);
            if (s.elseStmt) {
                emitLabel(Lelse);
                genStmt(*s.elseStmt);
            }
            emitLabel(Ldone);
            return;
        }
        case ir::StmtKind::While: {
            std::string Lstart = newLabel(), Lbody = newLabel(), Lend = newLabel();
            std::string Lcont = s.postStmt ? newLabel() : Lstart;
            emitLabel(Lstart);
            genExpr(*s.cond);
            testTruthy(*s.cond);
            safeBranch("beq", Lend, Lbody);
            emitLabel(Lbody);
            loopLabels_.push_back({Lcont, Lend});
            genStmt(*s.loopBody);
            loopLabels_.pop_back();
            if (s.postStmt) {
                emitLabel(Lcont);
                genStmt(*s.postStmt);
            }
            emit("jmp", Lstart);
            emitLabel(Lend);
            return;
        }
        case ir::StmtKind::Break: {
            emit("jmp", loopLabels_.back().second);
            return;
        }
        case ir::StmtKind::Continue: {
            emit("jmp", loopLabels_.back().first);
            return;
        }
        case ir::StmtKind::Return: {
            if (s.initOrReturnOrExpr) genExpr(*s.initOrReturnOrExpr);
            emitEpilogue();
            emit("rts");
            return;
        }
        case ir::StmtKind::LocalDecl: {
            if (s.declSlot->arraySize > 0) {
                genLocalArrayInit(s.declSlot);
            } else if (s.initOrReturnOrExpr) {
                genExpr(*s.initOrReturnOrExpr);
                if (isWide(s.declSlot->type)) {
                    genWideStore(s.declSlot, wordCountOf(s.declSlot->type));
                } else {
                    storeAcToSlot(s.declSlot);
                }
            }
            return;
        }
        case ir::StmtKind::ExprStmt: {
            genExpr(*s.initOrReturnOrExpr);
            return;
        }
        case ir::StmtKind::Empty:
            return;
        case ir::StmtKind::Asm: {
            emit("__asmline", s.line);
            emitVerbatim(s.asmText);
            emit("__asmline", 0);
            return;
        }
        case ir::StmtKind::Label: {
            emitLabel(irLabel(s.labelId));
            return;
        }
        case ir::StmtKind::Goto: {
            emit("jmp", irLabel(s.labelId));
            return;
        }
    }
}

void W65816Codegen::genExpr(const ir::Expr &e) {
    switch (e.kind) {
        case ir::ExprKind::FloatLit:
            err(e.line, "float/double is not supported on this target (floatSupport() == None)");
        case ir::ExprKind::IntLit: {
            if (isWide(e.type)) {
                genWideLoadLiteral(e.intValue, wordCountOf(e.type));
                return;
            }
            emit("ldai", static_cast<uint16_t>(e.intValue));
            emit("sta", "ac");
            return;
        }
        case ir::ExprKind::Var: {
            if (isWide(e.slot->type)) {
                genWideLoad(e.slot, wordCountOf(e.slot->type));
                return;
            }
            loadSlotToAc(e.slot);
            return;
        }
        case ir::ExprKind::Index: {
            genIndex(e);
            return;
        }
        case ir::ExprKind::Assign: {
            if (e.lhs) {
                int w = widthOfType(e.slot->type);
                genIndexAddr(e.slot, *e.lhs);
                emit("lda", "ptr");
                emit("pha");
                genExpr(*e.rhs);
                emit("pla");
                emit("sta", "ptr");
                if (w > 2) {
                    genWideStoreAtPtr(wordCountOf(e.slot->type));
                } else if (w == 1) {
                    emit("ldyi", 0);
                    storeAcByte("(ptr), y");
                } else {
                    emit("ldyi", 0);
                    emit("lda", "ac");
                    emit("sta", "(ptr), y");
                }
                return;
            }
            genExpr(*e.rhs);
            if (isWide(e.slot->type)) {
                genWideStore(e.slot, wordCountOf(e.slot->type));
            } else {
                storeAcToSlot(e.slot);
            }
            return;
        }
        case ir::ExprKind::DerefAssign: {
            genExpr(*e.lhs);
            copy16("ptr", "ac");
            emit("lda", "ptr");
            emit("pha");
            genExpr(*e.rhs);
            emit("pla");
            emit("sta", "ptr");
            storeOperandAtPtr(e.type);
            return;
        }
        case ir::ExprKind::CompoundAssign: {
            if (e.lhs) {
                genIndexAddr(e.slot, *e.lhs);
                genCompoundThroughPtr(e);
                return;
            }
            genExpr(*e.rhs);
            copy16("bc", "ac");
            loadSlotToAc(e.slot);
            if (e.yieldOld) {
                emit("lda", "ac");
                emit("pha");
            }
            genCompoundOp(e.op, e.type, compoundRhsUnsigned(e));
            narrowAcTo(e.type);
            storeAcToSlot(e.slot);
            if (e.yieldOld) {
                emit("pla");
                emit("sta", "ac");
            }
            return;
        }
        case ir::ExprKind::CompoundDerefAssign: {
            genExpr(*e.lhs);
            copy16("ptr", "ac");
            genCompoundThroughPtr(e);
            return;
        }
        case ir::ExprKind::Ternary: {
            genExpr(*e.lhs);
            testTruthy(*e.lhs);
            std::string Lthen = newLabel();
            std::string Lelse = newLabel();
            std::string Ldone = newLabel();
            safeBranch("beq", Lelse, Lthen);
            emitLabel(Lthen);
            genExpr(*e.rhs);
            emit("jmp", Ldone);
            emitLabel(Lelse);
            genExpr(*e.elseExpr);
            emitLabel(Ldone);
            return;
        }
        case ir::ExprKind::Unary: {
            bool wide = isWide(e.rhs->type);
            if (e.op == "-") {
                genExpr(*e.rhs);
                if (wide) {
                    negateWideBuffer("wac", wordCountOf(e.rhs->type));
                } else {
                    emit("ldai", 0);
                    emit("sec");
                    emit("sbc", "ac");
                    emit("sta", "ac");
                }
            } else if (e.op == "!") {
                genLogicalNot(*e.rhs);
            } else if (e.op == "*") {
                genExpr(*e.rhs);
                copy16("ptr", "ac");
                loadOperandAtPtr(e.type);
            } else if (e.op == "~") {
                genExpr(*e.rhs);
                if (wide) {
                    int n = wordCountOf(e.rhs->type);
                    for (int i = 0; i < n; i++) {
                        std::string w = wordAt("wac", i);
                        emit("lda", w);
                        emit("eori", 0xFFFF);
                        emit("sta", w);
                    }
                } else {
                    emit("lda", "ac");
                    emit("eori", 0xFFFF);
                    emit("sta", "ac");
                }
            } else {
                genAddrOf(*e.rhs);
            }
            return;
        }
        case ir::ExprKind::Call: {
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                int w = std::max(widthOfType(e.args[i]->type), 2);
                totalBytes += w;
                addConst16("sp", "sp", -w);
                if (w > 2) {
                    for (int b = 0; b < w; b += 2) {
                        emit("ldyi", b);
                        emit("lda", wordAt("wac", b / 2));
                        emit("sta", "(sp), y");
                    }
                } else {
                    storeIndirect("sp", "ac");
                }
            }
            emit("jsr", label(e.func));
            if (totalBytes > 0) addConst16("sp", "sp", totalBytes);
            return;
        }
        case ir::ExprKind::CallPtr: {
            // Same stack-based argument convention as the Call case above - the callee's
            // own entry address is evaluated LAST, after every argument is already
            // pushed, since genExpr() uses `ac` as scratch and would otherwise clobber it
            // before the call. The 65816 has no indirect JSR either (only JSR (abs,X),
            // for compile-time jump tables, and JSL (abs,X) doesn't exist at all) - same
            // "jsr Lt; bra Ldone; Lt: jmp (ptr)" trampoline as
            // M6502Codegen.cpp/M65C02Codegen.cpp.
            int totalBytes = 0;
            for (size_t i = e.args.size(); i-- > 0;) {
                genExpr(*e.args[i]);
                int w = std::max(widthOfType(e.args[i]->type), 2);
                totalBytes += w;
                addConst16("sp", "sp", -w);
                if (w > 2) {
                    for (int b = 0; b < w; b += 2) {
                        emit("ldyi", b);
                        emit("lda", wordAt("wac", b / 2));
                        emit("sta", "(sp), y");
                    }
                } else {
                    storeIndirect("sp", "ac");
                }
            }
            genExpr(*e.lhs);
            copy16("ptr", "ac");
            std::string Lt = newLabel();
            std::string Ldone = newLabel();
            emit("jsr", Lt);
            emit("bra", Ldone);
            emitLabel(Lt);
            emit("jmp", "(ptr)");
            emitLabel(Ldone);
            if (totalBytes > 0) addConst16("sp", "sp", totalBytes);
            return;
        }
        case ir::ExprKind::Binary: {
            genBinary(e);
            return;
        }
        case ir::ExprKind::Intrinsic: {
            emit(e.op == "ion" ? "cli" : "sei");
            return;
        }
        case ir::ExprKind::Convert: {
            genConvert(e);
            return;
        }
        case ir::ExprKind::Func:
            err(e.line, "internal: Func reached genExpr - should only ever appear as '&'s operand");
    }
}

void W65816Codegen::genIndexAddr(const ir::Slot *slot, const ir::Expr &idxExpr) {
    genExpr(idxExpr);
    int shift = elemShift(slot->type);
    if (shift >= 0) {
        for (int i = 0; i < shift; i++) emit("asl", "ac");
    } else {
        emit("lda", "ac");
        emit("sta", "bc");
        emit("ldai", widthOfType(slot->type));
        emit("sta", "dx");
        genMulCore();
    }
    if (slot->arraySize > 0) {
        if (slot->kind == ir::SlotKind::Global) {
            std::string lbl = label(slot);
            emit("clc");
            emit("lda", "ac");
            emit("adci", lbl);
            emit("sta", "ptr");
        } else {
            addConst16("ptr", "fp", -ir::localLowOffset(*slot, typeWidths()));
            add16("ptr", "ptr", "ac");
        }
    } else if (slot->kind == ir::SlotKind::Global) {
        std::string lbl = label(slot);
        add16("ptr", "ac", lbl);
    } else {
        slotAddrToPtr(slot);
        loadIndirect("ptr", "bc");
        add16("ptr", "ac", "bc");
    }
}

void W65816Codegen::genIndex(const ir::Expr &e) {
    genIndexAddr(e.slot, *e.lhs);
    int w = widthOfType(e.slot->type);
    if (w > 2) {
        genWideLoadAtPtr(wordCountOf(e.slot->type));
        return;
    }
    if (w == 1) {
        emit("ldyi", 0);
        loadByteToAc("(ptr), y", e.slot->type.isUnsigned);
        return;
    }
    emit("ldyi", 0);
    emit("lda", "(ptr), y");
    emit("sta", "ac");
}

void W65816Codegen::genAddrOf(const ir::Expr &operand) {
    if (operand.kind == ir::ExprKind::Var) {
        if (operand.slot->kind == ir::SlotKind::Global) {
            emit("ldai", label(operand.slot));
            emit("sta", "ac");
        } else {
            slotAddrToPtr(operand.slot);
            copy16("ac", "ptr");
        }
        return;
    }
    if (operand.kind == ir::ExprKind::Index) {
        genIndexAddr(operand.slot, *operand.lhs);
        copy16("ac", "ptr");
        return;
    }
    if (operand.kind == ir::ExprKind::Func) {
        emit("ldai", label(operand.func));
        emit("sta", "ac");
        return;
    }
    err(operand.line, "internal: unhandled addressable-operand kind");
}

void W65816Codegen::genConvert(const ir::Expr &e) {
    Type from = e.lhs->type;
    Type to = e.type;
    bool fromWide = isWide(from);
    bool toWide = isWide(to);
    auto narrowCharFixup = [&]() {
        if (widthOfType(to) != 1) return;
        charExtendAc(to.isUnsigned);
    };
    if (!fromWide && !toWide) {
        genExpr(*e.lhs);
        narrowCharFixup();
        return;
    }
    if (fromWide && !toWide) {
        genExpr(*e.lhs);
        emit("lda", wordAt("wac", 0));
        emit("sta", "ac");
        narrowCharFixup();
        return;
    }
    if (!fromWide && toWide) {
        int toWords = wordCountOf(to);
        genExpr(*e.lhs);
        emit("lda", "ac");
        emit("sta", wordAt("wac", 0));
        if (toWords > 1) {
            if (isPointer(from) || from.isUnsigned) {
                emit("stz", "dx");
            } else {
                emit("lda", "ac");
                emit("andi", 0x8000);
                std::string Lneg = newLabel(), Ldone = newLabel();
                emit("stz", "dx");
                emit("beq", Ldone);
                emitLabel(Lneg);
                emit("ldai", 0xFFFF);
                emit("sta", "dx");
                emitLabel(Ldone);
            }
            emit("lda", "dx");
            for (int i = 1; i < toWords; i++) emit("sta", wordAt("wac", i));
        }
        return;
    }
    int fromWords = wordCountOf(from);
    int toWords = wordCountOf(to);
    genExpr(*e.lhs);
    if (toWords > fromWords) {
        if (from.isUnsigned) {
            emit("stz", "dx");
        } else {
            emit("lda", wordAt("wac", fromWords - 1));
            emit("andi", 0x8000);
            std::string Lneg = newLabel(), Ldone = newLabel();
            emit("stz", "dx");
            emit("beq", Ldone);
            emitLabel(Lneg);
            emit("ldai", 0xFFFF);
            emit("sta", "dx");
            emitLabel(Ldone);
        }
        emit("lda", "dx");
        for (int i = fromWords; i < toWords; i++) emit("sta", wordAt("wac", i));
    }
}

void W65816Codegen::genWideAdd(const ir::Expr &lhs, const ir::Expr &rhs, bool isAdd, int words) {
    genExpr(lhs);
    pushWide("wac", words);
    genExpr(rhs);
    popWide("wbc", words);
    emit(isAdd ? "clc" : "sec");
    for (int i = 0; i < words; i++) {
        emit("lda", wordAt("wbc", i));
        emit(isAdd ? "adc" : "sbc", wordAt("wac", i));
        emit("sta", wordAt("wac", i));
    }
}

void W65816Codegen::genWideBitwise(const ir::Expr &lhs, const ir::Expr &rhs, const std::string &op, int words) {
    genExpr(lhs);
    pushWide("wac", words);
    genExpr(rhs);
    popWide("wbc", words);
    const char *insn = (op == "&") ? "and" : (op == "|") ? "ora" : "eor";
    for (int i = 0; i < words; i++) {
        emit("lda", wordAt("wbc", i));
        emit(insn, wordAt("wac", i));
        emit("sta", wordAt("wac", i));
    }
}

void W65816Codegen::emitWideEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, int words, bool wantEqual) {
    genExpr(lhs);
    pushWide("wac", words);
    genExpr(rhs);
    popWide("wbc", words);
    emit("lda", wordAt("wbc", 0));
    emit("eor", wordAt("wac", 0));
    emit("sta", "dx");
    for (int i = 1; i < words; i++) {
        emit("lda", wordAt("wbc", i));
        emit("eor", wordAt("wac", i));
        emit("ora", "dx");
        emit("sta", "dx");
    }
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    emit("lda", "dx");
    safeBranch(wantEqual ? "beq" : "bne", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

void W65816Codegen::emitWideLessCompare(const ir::Expr &a, const ir::Expr &b, bool isUnsigned, int words,
                                         bool invert) {
    genExpr(a);
    pushWide("wac", words);
    genExpr(b);
    popWide("wbc", words);
    emit("sec");
    for (int i = 0; i < words; i++) {
        emit("lda", wordAt("wbc", i));
        emit("sbc", wordAt("wac", i));
    }
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (isUnsigned) {
        safeBranch(invert ? "bcs" : "bcc", Ltrue, Lfalse);
    } else {
        std::string Lfixskip = newLabel();
        emit("bvc", Lfixskip);
        emit("eori", 0x8000);
        emitLabel(Lfixskip);
        safeBranch(invert ? "bpl" : "bmi", Ltrue, Lfalse);
    }
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

void W65816Codegen::genWideCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned,
                                    int words) {
    if (op == "==") return emitWideEqualityCompare(lhs, rhs, words, /*wantEqual=*/true);
    if (op == "!=") return emitWideEqualityCompare(lhs, rhs, words, /*wantEqual=*/false);
    if (op == "<") return emitWideLessCompare(lhs, rhs, isUnsigned, words, /*invert=*/false);
    if (op == ">") return emitWideLessCompare(rhs, lhs, isUnsigned, words, /*invert=*/false);
    if (op == "<=") return emitWideLessCompare(rhs, lhs, isUnsigned, words, /*invert=*/true);
    if (op == ">=") return emitWideLessCompare(lhs, rhs, isUnsigned, words, /*invert=*/true);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

void W65816Codegen::genWideShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned, int words) {
    genExpr(lhs);
    pushWide("wac", words);
    genExpr(rhs);
    emit("lda", "ac");
    emit("sta", "cx");
    popWide("wac", words);
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("lda", "cx");
    safeBranch("beq", Ldone, Lbody);
    emitLabel(Lbody);
    if (isLeft) {
        emit("asl", wordAt("wac", 0));
        for (int i = 1; i < words; i++) emit("rol", wordAt("wac", i));
    } else if (isUnsigned) {
        emit("lsr", wordAt("wac", words - 1));
        for (int i = words - 2; i >= 0; i--) emit("ror", wordAt("wac", i));
    } else {
        emit("lda", wordAt("wac", words - 1));
        emit("sta", "dx");
        emit("asl", "dx");
        emit("ror", wordAt("wac", words - 1));
        for (int i = words - 2; i >= 0; i--) emit("ror", wordAt("wac", i));
    }
    emit("dec", "cx");
    emit("jmp", Lloop);
    emitLabel(Ldone);
}

void W65816Codegen::genWideMul(const ir::Expr &lhs, const ir::Expr &rhs, int words) {
    genExpr(lhs);
    pushWide("wac", words);
    genExpr(rhs);
    popWide("wbc", words);
    for (int i = 0; i < words; i++) {
        emit("ldai", 0);
        emit("sta", wordAt("wtmp", i));
    }
    emit("ldai", 16 * words);
    emit("sta", "cx");
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    std::string Ladd = newLabel(), Lskipadd = newLabel();
    emitLabel(Lloop);
    emit("lda", "cx");
    safeBranch("beq", Ldone, Lbody);
    emitLabel(Lbody);
    emit("lda", wordAt("wac", 0));
    emit("andi", 1);
    safeBranch("bne", Ladd, Lskipadd);
    emitLabel(Ladd);
    emit("clc");
    for (int i = 0; i < words; i++) {
        emit("lda", wordAt("wtmp", i));
        emit("adc", wordAt("wbc", i));
        emit("sta", wordAt("wtmp", i));
    }
    emitLabel(Lskipadd);
    emit("asl", wordAt("wbc", 0));
    for (int i = 1; i < words; i++) emit("rol", wordAt("wbc", i));
    emit("lsr", wordAt("wac", words - 1));
    for (int i = words - 2; i >= 0; i--) emit("ror", wordAt("wac", i));
    emit("dec", "cx");
    emit("jmp", Lloop);
    emitLabel(Ldone);
    copyWide("wac", "wtmp", words);
}

void W65816Codegen::genWideDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned,
                                   int words) {
    auto isNegWord = [&](const std::string &srcWord, const char *dst) {
        emit("lda", srcWord);
        emit("andi", 0x8000);
        std::string Lneg = newLabel(), Ldone = newLabel();
        // `stz`, not `ldai 0; sta` - see genDivModCore()'s own isNeg() for why.
        emit("stz", dst);
        safeBranch("beq", Ldone, Lneg);
        emitLabel(Lneg);
        emit("ldai", 1);
        emit("sta", dst);
        emitLabel(Ldone);
    };
    auto negateIfFlag = [&](const char *flag, const char *buf) {
        std::string Lskip = newLabel(), Ldo = newLabel();
        emit("lda", flag);
        safeBranch("beq", Lskip, Ldo);
        emitLabel(Ldo);
        negateWideBuffer(buf, words);
        emitLabel(Lskip);
    };
    genExpr(lhs);
    pushWide("wac", words);
    genExpr(rhs);
    popWide("wbc", words);
    // Two one-word sign flags, in `dx` and `ptr` - `ptr` is genuinely free for the rest of this
    // function (unlike M65C02Codegen.cpp's byte-granular equivalent, which packs both flags
    // into its own 16-bit `dx` register's own two BYTES: "dx"/"dx+1". That trick doesn't carry
    // over to a native 16-bit register - `dx+2` would land on `sp`, corrupting the software
    // call-frame stack pointer for the rest of this division).
    if (!isUnsigned) {
        isNegWord(wordAt("wbc", words - 1), "dx");
        isNegWord(wordAt("wac", words - 1), "ptr");
        negateIfFlag("dx", "wbc");
        negateIfFlag("ptr", "wac");
    }
    for (int i = 0; i < words; i++) {
        emit("ldai", 0);
        emit("sta", wordAt("wtmp", i));
        emit("sta", wordAt("wtmp2", i));
    }
    emit("ldai", 16 * words);
    emit("sta", "cx");
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    std::string Lrestore = newLabel(), Lsetbit = newLabel(), Lshiftq = newLabel();
    emitLabel(Lloop);
    emit("lda", "cx");
    safeBranch("beq", Ldone, Lbody);
    emitLabel(Lbody);
    emit("asl", wordAt("wbc", 0));
    for (int i = 1; i < words; i++) emit("rol", wordAt("wbc", i));
    for (int i = 0; i < words; i++) emit("rol", wordAt("wtmp", i));
    emit("sec");
    for (int i = 0; i < words; i++) {
        emit("lda", wordAt("wtmp", i));
        emit("sbc", wordAt("wac", i));
        emit("sta", wordAt("wtmp", i));
    }
    safeBranch("bcs", Lsetbit, Lrestore);
    emitLabel(Lrestore);
    emit("clc");
    for (int i = 0; i < words; i++) {
        emit("lda", wordAt("wtmp", i));
        emit("adc", wordAt("wac", i));
        emit("sta", wordAt("wtmp", i));
    }
    emit("clc");
    emit("jmp", Lshiftq);
    emitLabel(Lsetbit);
    emit("sec");
    emitLabel(Lshiftq);
    for (int i = 0; i < words; i++) emit("rol", wordAt("wtmp2", i));
    emit("dec", "cx");
    emit("jmp", Lloop);
    emitLabel(Ldone);
    if (!isUnsigned) {
        emit("lda", "dx");
        emit("eor", "ptr");
        std::string Lskip = newLabel(), Ldo = newLabel();
        safeBranch("beq", Lskip, Ldo);
        emitLabel(Ldo);
        negateWideBuffer("wtmp2", words);
        emitLabel(Lskip);
        negateIfFlag("dx", "wtmp");
    }
    copyWide("wac", wantRemainder ? "wtmp" : "wtmp2", words);
}

void W65816Codegen::testTruthy(const ir::Expr &e) {
    if (!isWide(e.type)) {
        emit("lda", "ac");
        return;
    }
    int n = wordCountOf(e.type);
    emit("lda", wordAt("wac", 0));
    for (int i = 1; i < n; i++) emit("ora", wordAt("wac", i));
    emit("sta", "ac");
}

void W65816Codegen::genBinary(const ir::Expr &e) {
    const std::string &op = e.op;
    if (op == "&&") {
        genLogicalAnd(*e.lhs, *e.rhs);
        return;
    }
    if (op == "||") {
        genLogicalOr(*e.lhs, *e.rhs);
        return;
    }
    Type operandType = e.lhs->type;
    bool wide = isWide(operandType);
    bool isUnsigned = operandType.isUnsigned;
    int words = wide ? wordCountOf(operandType) : 1;
    if (op == "+" || op == "-") {
        if (wide) {
            genWideAdd(*e.lhs, *e.rhs, op == "+", words);
            return;
        }
        genExpr(*e.lhs);
        emit("lda", "ac");
        emit("pha");
        genExpr(*e.rhs);
        emit("pla");
        emit("sta", "bc");
        if (op == "+") {
            emit("clc");
            emit("lda", "bc");
            emit("adc", "ac");
            emit("sta", "ac");
        } else {
            emit("sec");
            emit("lda", "bc");
            emit("sbc", "ac");
            emit("sta", "ac");
        }
        return;
    }
    if (op == "*") {
        if (wide) {
            genWideMul(*e.lhs, *e.rhs, words);
        } else {
            genMul(*e.lhs, *e.rhs);
        }
        return;
    }
    if (op == "/" || op == "%") {
        if (wide) {
            genWideDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/op == "%", isUnsigned, words);
        } else {
            genDivMod(*e.lhs, *e.rhs, /*wantRemainder=*/op == "%", isUnsigned);
        }
        return;
    }
    if (op == "&" || op == "|" || op == "^") {
        if (wide) {
            genWideBitwise(*e.lhs, *e.rhs, op, words);
            return;
        }
        genExpr(*e.lhs);
        emit("lda", "ac");
        emit("pha");
        genExpr(*e.rhs);
        emit("pla");
        emit("sta", "bc");
        const char *insn = (op == "&") ? "and" : (op == "|") ? "ora" : "eor";
        emit("lda", "bc");
        emit(insn, "ac");
        emit("sta", "ac");
        return;
    }
    if (op == "<<" || op == ">>") {
        if (wide) {
            genWideShift(*e.lhs, *e.rhs, op == "<<", isUnsigned, words);
            return;
        }
        genShift(*e.lhs, *e.rhs, op == "<<", isUnsigned);
        return;
    }
    if (wide) {
        genWideCompare(op, *e.lhs, *e.rhs, isUnsigned, words);
        return;
    }
    genCompare(op, *e.lhs, *e.rhs, isUnsigned);
}

void W65816Codegen::genShiftCore(bool isLeft, bool isUnsigned) {
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("lda", "cx");
    safeBranch("beq", Ldone, Lbody);
    emitLabel(Lbody);
    if (isLeft) {
        emit("asl", "ac");
    } else if (isUnsigned) {
        emit("lsr", "ac");
    } else {
        emit("lda", "ac");
        emit("sta", "bc");
        emit("asl", "bc");
        emit("ror", "ac");
    }
    emit("dec", "cx");
    emit("jmp", Lloop);
    emitLabel(Ldone);
}

void W65816Codegen::genShift(const ir::Expr &lhs, const ir::Expr &rhs, bool isLeft, bool isUnsigned) {
    genExpr(lhs);
    emit("lda", "ac");
    emit("pha");
    genExpr(rhs);
    emit("lda", "ac");
    emit("sta", "cx");
    emit("pla");
    emit("sta", "ac");
    genShiftCore(isLeft, isUnsigned);
}

void W65816Codegen::genMulCore() {
    zeroZp("ac");
    emit("ldai", 16);
    emit("sta", "cx");
    std::string Lloop = newLabel(), Lbody = newLabel(), Ldone = newLabel();
    std::string Ladd = newLabel(), Lskipadd = newLabel();
    emitLabel(Lloop);
    emit("lda", "cx");
    safeBranch("beq", Ldone, Lbody);
    emitLabel(Lbody);
    emit("lda", "dx");
    emit("andi", 1);
    safeBranch("bne", Ladd, Lskipadd);
    emitLabel(Ladd);
    emit("clc");
    emit("lda", "ac");
    emit("adc", "bc");
    emit("sta", "ac");
    emitLabel(Lskipadd);
    emit("asl", "bc");
    emit("lsr", "dx");
    emit("dec", "cx");
    emit("jmp", Lloop);
    emitLabel(Ldone);
}

void W65816Codegen::genMul(const ir::Expr &lhs, const ir::Expr &rhs) {
    genExpr(lhs);
    emit("lda", "ac");
    emit("pha");
    genExpr(rhs);
    copy16("dx", "ac");
    emit("pla");
    emit("sta", "bc");
    genMulCore();
}

void W65816Codegen::genDivModCore(bool wantRemainder, bool isUnsigned) {
    auto negate16 = [&](const char *lbl) {
        emit("ldai", 0);
        emit("sec");
        emit("sbc", lbl);
        emit("sta", lbl);
    };
    auto isNeg = [&](const char *lbl, const char *dst) {
        emit("lda", lbl);
        emit("andi", 0x8000);
        std::string Lneg = newLabel(), Ldone = newLabel();
        // `stz`, not `ldai 0; sta` - a store never touches the N/Z flags the way a load would,
        // and the very next thing here tests the Z flag `andi` just set (zero iff not negative).
        emit("stz", dst);
        safeBranch("beq", Ldone, Lneg);
        emitLabel(Lneg);
        emit("ldai", 1);
        emit("sta", dst);
        emitLabel(Ldone);
    };
    auto negateIf = [&](const char *flag, const char *lbl) {
        std::string Lskip = newLabel(), Ldo = newLabel();
        emit("lda", flag);
        safeBranch("beq", Lskip, Ldo);
        emitLabel(Ldo);
        negate16(lbl);
        emitLabel(Lskip);
    };
    // Two one-word sign flags, in `ptr` and `cx` - genuinely free for the rest of this function
    // (unlike M65C02Codegen.cpp's byte-granular equivalent, which packs both flags into its own
    // 16-bit `ptr` register's own two BYTES: "ptr"/"ptr+1". That trick doesn't carry over to a
    // native 16-bit register - `ptr+2` would land on `ac`, which this loop uses as the running
    // quotient, corrupting both the flag and the quotient).
    if (!isUnsigned) {
        isNeg("dx", "ptr");
        isNeg("bc", "cx");
        negateIf("ptr", "dx");
        negateIf("cx", "bc");
    }
    zeroZp("ac");
    std::string Lloop = newLabel(), Lcommit = newLabel(), Llt = newLabel(), Ldone = newLabel();
    emitLabel(Lloop);
    emit("sec");
    emit("lda", "dx");
    emit("sbc", "bc");
    emit("pha");
    safeBranch("bcs", Lcommit, Llt);
    emitLabel(Lcommit);
    emit("pla");
    emit("sta", "dx");
    inc16("ac");
    emit("jmp", Lloop);
    emitLabel(Llt);
    emit("pla");
    emit("jmp", Ldone);
    emitLabel(Ldone);
    if (!isUnsigned) {
        emit("lda", "ptr");
        emit("eor", "cx");
        std::string Lskip = newLabel(), Ldo = newLabel();
        safeBranch("beq", Lskip, Ldo);
        emitLabel(Ldo);
        negate16("ac");
        emitLabel(Lskip);
        negateIf("ptr", "dx");
    }
    if (wantRemainder) copy16("ac", "dx");
}

void W65816Codegen::genDivMod(const ir::Expr &lhs, const ir::Expr &rhs, bool wantRemainder, bool isUnsigned) {
    genExpr(lhs);
    emit("lda", "ac");
    emit("pha");
    genExpr(rhs);
    copy16("bc", "ac");
    emit("pla");
    emit("sta", "dx");
    genDivModCore(wantRemainder, isUnsigned);
}

void W65816Codegen::genCompare(const std::string &op, const ir::Expr &lhs, const ir::Expr &rhs, bool isUnsigned) {
    if (op == "==") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/true);
    if (op == "!=") return emitEqualityCompare(lhs, rhs, /*wantEqual=*/false);
    if (op == "<") return emitLessCompare(lhs, rhs, isUnsigned, /*invert=*/false);
    if (op == ">") return emitLessCompare(rhs, lhs, isUnsigned, /*invert=*/false);
    if (op == "<=") return emitLessCompare(rhs, lhs, isUnsigned, /*invert=*/true);
    if (op == ">=") return emitLessCompare(lhs, rhs, isUnsigned, /*invert=*/true);
    err(lhs.line, "internal: unhandled comparison operator '" + op + "'");
}

void W65816Codegen::emitEqualityCompare(const ir::Expr &lhs, const ir::Expr &rhs, bool wantEqual) {
    genExpr(lhs);
    emit("lda", "ac");
    emit("pha");
    genExpr(rhs);
    emit("pla");
    emit("sta", "bc");
    emit("sec");
    emit("lda", "bc");
    emit("sbc", "ac");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch(wantEqual ? "beq" : "bne", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

void W65816Codegen::emitLessCompare(const ir::Expr &a, const ir::Expr &b, bool isUnsigned, bool invert) {
    genExpr(a);
    emit("lda", "ac");
    emit("pha");
    genExpr(b);
    emit("pla");
    emit("sta", "bc");
    emit("sec");
    emit("lda", "bc");
    emit("sbc", "ac");
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    if (isUnsigned) {
        safeBranch(invert ? "bcs" : "bcc", Ltrue, Lfalse);
    } else {
        std::string Lfixskip = newLabel();
        emit("bvc", Lfixskip);
        emit("eori", 0x8000);
        emitLabel(Lfixskip);
        safeBranch(invert ? "bpl" : "bmi", Ltrue, Lfalse);
    }
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

void W65816Codegen::genLogicalAnd(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lcont = newLabel(), Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    safeBranch("beq", Lfalse, Lcont);
    emitLabel(Lcont);
    genExpr(rhs);
    testTruthy(rhs);
    safeBranch("beq", Lfalse, Ltrue);
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

void W65816Codegen::genLogicalOr(const ir::Expr &lhs, const ir::Expr &rhs) {
    std::string Lcont = newLabel(), Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    genExpr(lhs);
    testTruthy(lhs);
    safeBranch("bne", Ltrue, Lcont);
    emitLabel(Lcont);
    genExpr(rhs);
    testTruthy(rhs);
    safeBranch("bne", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

void W65816Codegen::genLogicalNot(const ir::Expr &rhs) {
    genExpr(rhs);
    testTruthy(rhs);
    std::string Ltrue = newLabel(), Lfalse = newLabel(), Ldone = newLabel();
    safeBranch("beq", Ltrue, Lfalse);
    emitLabel(Ltrue);
    emit("ldai", 1);
    emit("sta", "ac");
    emit("jmp", Ldone);
    emitLabel(Lfalse);
    zeroZp("ac");
    emitLabel(Ldone);
}

std::optional<std::string> W65816Codegen::assembleInProcess(const std::string &asmText,
                                                             const std::string &format) const {
    if (format == "raw") return assembleW65816(asmText);
    // "snesrom" (src/fileformat/snesrom/SnesRomFormat.h) resolves through here via
    // FileFormat.cpp's fileFormatKindFromName().
    if (auto kind = fileFormatKindFromName(format)) {
        ObjectFile obj = assembleW65816Object(asmText);
        return makeFileFormatWriter(*kind)->write(obj);
    }
    return std::nullopt;
}

std::optional<std::string> W65816Codegen::debugMap(const std::string &asmText, const std::string &format,
        const std::string &sourcePath) const {
    (void)format;
    return assembleW65816DebugMap(asmText, sourcePath, debugSymbols_);
}

std::optional<std::string> W65816Codegen::debugMapPreLink(const std::string &asmText,
                                                    const std::string &sourcePath) const {
    return assembleW65816DebugMap(asmText, sourcePath, debugSymbols_, /*allowExternal=*/true);
}

void W65816Codegen::emitSourceLine(int line) {
    if (!debugMapEnabled_ || line == 0 || line == lastDebugLine_) return;
    emitRaw(cat("__line ", line));
    lastDebugLine_ = line;
}

}  // namespace rcc
