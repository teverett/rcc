#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace rcc {

// Encodes the real binary MoarVM bytecode format (header/strings/frames/callsites/
// bytecode - see docs/platforms.md's moarvm section) as MoarVmCodegen walks the IR. There is
// no official textual MoarVM assembly language to parse (unlike every real-ISA backend's
// VaxAssembler-style text assembler), so this class is driven programmatically instead of
// from text: MoarVmCodegen calls its emit*() methods directly in instruction order, one
// frame at a time, and finish() lays out and returns the complete file bytes.
//
// Every op this class can emit is described once in ops() (name, MoarVM op number, operand
// shape - tests/isa/moarvm.txt is the manifest it is checked against). Every emit goes
// through that table, which checks each register operand against the type its local was
// declared with (MoarVM's own bytecode validator rejects a mismatch at load time) and
// appends one line to a human-readable listing (listing()).
//
// Every local/register is a plain 0-based index into the current frame's locals, typed
// Int64/UInt64/Str/Obj at declaration (addLocal()); MoarVM has no untyped registers.
class MoarVmAssembler {
   public:
    enum class LocalType { Int64 = 4, Str = 7, Obj = 8, UInt64 = 20 };

    // One operand of an op, in encoding order. Reg* operands are 2-byte local indices
    // (W = written, R = read; Any = any type, but every Any operand of one op must match);
    // Lit16/Lit32/Lit64 are little-endian signed immediates; StrIdx is a 4-byte string-heap
    // index; Ins is a 4-byte bytecode offset within the frame (a label); Coderef is a 2-byte
    // frame index; Callsite is a 2-byte callsite-table index.
    enum class Operand {
        WInt, RInt, WUInt, RUInt, WStr, RStr, WObj, RObj, WAny, RAny,
        Lit16, Lit32, Lit64, StrIdx, Ins, Coderef, Callsite
    };
    struct OpInfo {
        const char *name;
        uint16_t code;
        std::vector<Operand> operands;
    };
    static const std::vector<OpInfo> &ops();
    static const OpInfo *findOp(const std::string &name);
    static const OpInfo *findOp(uint16_t code);

    // Interns a string in the shared string heap (entry 0 is always "", required for the
    // header's HLL-name field even though this target has no HLL). Returns its heap index.
    int internString(const std::string &s);

    // Interns a callsite descriptor (one MVM_CALLSITE_ARG_* flag byte per argument, in
    // order - see docs/platforms.md). Returns its callsite-table index.
    static constexpr uint8_t kArgObj = 1;
    static constexpr uint8_t kArgInt = 2;
    int internCallsite(const std::vector<uint8_t> &argFlags);

    // Starts a new frame and returns its 0-based frame index. `name` becomes the frame's
    // name in the file (shown by `moar --dump`); it need not be unique.
    int beginFrame(const std::string &name);
    int addLocal(LocalType type);
    void endFrame();

    // A label is a position in the CURRENT frame's bytecode, fixed up to a real byte offset
    // once every instruction before it has been emitted (placeLabel()).
    int newLabel();
    void placeLabel(int labelId);

    // Emits one op from ops() with its operands in encoding order: a local index for a Reg*
    // operand, the immediate for Lit*/StrIdx/Coderef/Callsite, a label id for Ins. Throws for
    // an unknown op, a wrong operand count, an immediate out of range, or a register whose
    // declared type doesn't match the operand.
    void emit(const std::string &opName, const std::vector<int64_t> &operands);

    void emitCheckarity(int16_t minArgs, int16_t maxArgs);
    // Picks the shortest of const_i64_16/const_i64_32/const_i64 that holds `value`.
    void emitConstI64(int dst, int64_t value);
    void emitConstStr(int dst, int strIdx);
    void emitSet(int dst, int src);
    void emitGoto(int labelId);
    void emitIfI(int cond, int labelId);
    void emitUnlessI(int cond, int labelId);
    // opcode is any three-register op in ops() (eq_i, add_i, div_u, lt_u, concat_s, ...).
    void emitBinOp(int opcode, int dst, int a, int b);
    // opcode is any two-register op in ops() (neg_i, bnot_i, not_i, chr, coerce_iu, ...).
    void emitUnOp(int opcode, int dst, int src);
    void emitParamRpI(int dst, int16_t paramIndex);
    void emitParamRpO(int dst, int16_t paramIndex);
    // `calleeFrameIdx` is a FRAME TABLE index, not a local - see docs/platforms.md.
    void emitGetCode(int dst, int calleeFrameIdx);
    void emitReturnI(int src);
    void emitReturnVoid();
    void emitSay(int strReg);
    void emitExit(int codeReg);
    // `argRegs` must match the callsite's flags one for one (obj flag -> obj local, int flag
    // -> int local).
    void emitDispatchI(int dst, const std::string &dispatcherName, int callsiteIdx, const std::vector<int> &argRegs);
    void emitAtposI(int dst, int arrayReg, int indexReg);
    void emitBindposI(int arrayReg, int indexReg, int valueReg);
    void emitAtposO(int dst, int arrayReg, int indexReg);
    void emitBindposO(int arrayReg, int indexReg, int valueReg);
    // `create()`'s instance grows on demand as bindpos_i/bindpos_o writes reach past its
    // current size - MoarVM's VMArray REPR needs no explicit size/dimensions call first.
    void emitCreate(int dst, int typeReg);
    void emitBootIntArray(int dst);
    void emitBootArray(int dst);

    // The frame index that `moar` invokes first; must be set exactly once before finish().
    void setMainFrame(int frameIdx);

    // Lays out and returns the complete binary .moarvm file.
    std::string finish();

    // The human-readable listing of frame `frameIdx` (one line per op, label and frame
    // header) - not re-assemblable, there being no MoarVM assembly syntax to re-assemble.
    const std::string &listing(int frameIdx) const { return frames_.at(static_cast<size_t>(frameIdx)).listing; }
    // The raw instruction bytes of frame `frameIdx`, offset 0 being its first op.
    const std::string &frameBytecode(int frameIdx) const {
        return frames_.at(static_cast<size_t>(frameIdx)).bytecode;
    }

   private:
    struct Frame {
        std::string name;
        std::vector<LocalType> locals;
        std::string bytecode;  // this frame's own instruction bytes, byte-addressed from 0
        // Byte offset (within `bytecode`) of a goto/if_i/unless_i's 4-byte `ins` operand,
        // paired with the label it targets - patched once every label in this frame has a
        // known final offset (see endFrame()).
        std::vector<std::pair<size_t, int>> labelFixups;
        std::unordered_map<int, size_t> labelOffsets;
        std::string listing;
    };

    void write16(std::string &buf, uint16_t v);
    void write32(std::string &buf, uint32_t v);
    void checkReg(const OpInfo &op, int64_t reg, LocalType want);
    Frame &cur();

    std::vector<Frame> frames_;
    int currentFrame_ = -1;
    int nextLabelId_ = 0;

    std::vector<std::string> strings_;
    std::unordered_map<std::string, int> stringIndex_;

    std::vector<std::vector<uint8_t>> callsites_;

    int mainFrame_ = -1;
};

}  // namespace rcc
