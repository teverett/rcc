#include "MoarVmAssembler.h"

#include <stdexcept>

namespace rcc {

// Op numbers and operand shapes are MoarVM 2026.11's (bytecode version 7), as generated from
// that release's src/core/oplist into include/moar/core/ops.h and share/nqp/lib/MAST/Ops.nqp -
// see tests/isa/moarvm.txt, which tests/moarvm_ops_manifest_test.py checks against an installed
// Ops.nqp.
namespace {
using O = MoarVmAssembler::Operand;

constexpr uint32_t kHeaderSize = 96;
constexpr uint32_t kBytecodeVersion = 7;

const char *typeName(MoarVmAssembler::LocalType t) {
    switch (t) {
        case MoarVmAssembler::LocalType::Int64:
            return "int64";
        case MoarVmAssembler::LocalType::UInt64:
            return "uint64";
        case MoarVmAssembler::LocalType::Str:
            return "str";
        case MoarVmAssembler::LocalType::Obj:
            return "obj";
    }
    return "?";
}

bool isWriteReg(O o) { return o == O::WInt || o == O::WUInt || o == O::WStr || o == O::WObj || o == O::WAny; }
bool isReadReg(O o) { return o == O::RInt || o == O::RUInt || o == O::RStr || o == O::RObj || o == O::RAny; }
}  // namespace

const std::vector<MoarVmAssembler::OpInfo> &MoarVmAssembler::ops() {
    static const std::vector<OpInfo> table = {
        {"const_i64", 4, {O::WInt, O::Lit64}},
        {"const_s", 7, {O::WStr, O::StrIdx}},
        {"set", 8, {O::WAny, O::RAny}},
        {"goto", 23, {O::Ins}},
        {"if_i", 24, {O::RInt, O::Ins}},
        {"unless_i", 25, {O::RInt, O::Ins}},
        {"return_i", 51, {O::RInt}},
        {"return", 55, {}},
        {"eq_i", 56, {O::WInt, O::RInt, O::RInt}},
        {"ne_i", 57, {O::WInt, O::RInt, O::RInt}},
        {"lt_i", 58, {O::WInt, O::RInt, O::RInt}},
        {"le_i", 59, {O::WInt, O::RInt, O::RInt}},
        {"gt_i", 60, {O::WInt, O::RInt, O::RInt}},
        {"ge_i", 61, {O::WInt, O::RInt, O::RInt}},
        {"add_i", 63, {O::WInt, O::RInt, O::RInt}},
        {"sub_i", 64, {O::WInt, O::RInt, O::RInt}},
        {"mul_i", 65, {O::WInt, O::RInt, O::RInt}},
        {"div_i", 66, {O::WInt, O::RInt, O::RInt}},
        {"div_u", 67, {O::WUInt, O::RUInt, O::RUInt}},
        {"mod_i", 68, {O::WInt, O::RInt, O::RInt}},
        {"mod_u", 69, {O::WUInt, O::RUInt, O::RUInt}},
        {"neg_i", 70, {O::WInt, O::RInt}},
        {"band_i", 76, {O::WInt, O::RInt, O::RInt}},
        {"bor_i", 77, {O::WInt, O::RInt, O::RInt}},
        {"bxor_i", 78, {O::WInt, O::RInt, O::RInt}},
        {"bnot_i", 79, {O::WInt, O::RInt}},
        {"blshift_i", 80, {O::WInt, O::RInt, O::RInt}},
        {"brshift_i", 81, {O::WInt, O::RInt, O::RInt}},
        {"not_i", 83, {O::WInt, O::RInt}},
        {"le_u", 110, {O::WInt, O::RUInt, O::RUInt}},
        {"lt_u", 111, {O::WInt, O::RUInt, O::RUInt}},
        {"ge_u", 115, {O::WInt, O::RUInt, O::RUInt}},
        {"gt_u", 125, {O::WInt, O::RUInt, O::RUInt}},
        {"checkarity", 140, {O::Lit16, O::Lit16}},
        {"param_rp_i", 141, {O::WInt, O::Lit16}},
        {"param_rp_o", 144, {O::WObj, O::Lit16}},
        {"getcode", 159, {O::WObj, O::Coderef}},
        {"concat_s", 208, {O::WStr, O::RStr, O::RStr}},
        {"chr", 229, {O::WStr, O::RInt}},
        {"create", 254, {O::WObj, O::RObj}},
        {"atpos_i", 290, {O::WInt, O::RObj, O::RInt}},
        {"atpos_o", 293, {O::WObj, O::RObj, O::RInt}},
        {"bindpos_i", 294, {O::RObj, O::RInt, O::RInt}},
        {"bindpos_o", 297, {O::RObj, O::RInt, O::RObj}},
        {"bootarray", 342, {O::WObj}},
        {"bootintarray", 343, {O::WObj}},
        {"say", 495, {O::RStr}},
        {"exit", 510, {O::RInt}},
        {"const_i64_16", 597, {O::WInt, O::Lit16}},
        {"const_i64_32", 598, {O::WInt, O::Lit32}},
        {"coerce_iu", 717, {O::WUInt, O::RInt}},
        {"coerce_ui", 718, {O::WInt, O::RUInt}},
        {"dispatch_i", 827, {O::WInt, O::StrIdx, O::Callsite}},
    };
    return table;
}

const MoarVmAssembler::OpInfo *MoarVmAssembler::findOp(const std::string &name) {
    for (const OpInfo &op : ops()) {
        if (name == op.name) return &op;
    }
    return nullptr;
}

const MoarVmAssembler::OpInfo *MoarVmAssembler::findOp(uint16_t code) {
    for (const OpInfo &op : ops()) {
        if (op.code == code) return &op;
    }
    return nullptr;
}

void MoarVmAssembler::write16(std::string &buf, uint16_t v) {
    buf.push_back(static_cast<char>(v & 0xFF));
    buf.push_back(static_cast<char>((v >> 8) & 0xFF));
}

void MoarVmAssembler::write32(std::string &buf, uint32_t v) {
    buf.push_back(static_cast<char>(v & 0xFF));
    buf.push_back(static_cast<char>((v >> 8) & 0xFF));
    buf.push_back(static_cast<char>((v >> 16) & 0xFF));
    buf.push_back(static_cast<char>((v >> 24) & 0xFF));
}

MoarVmAssembler::Frame &MoarVmAssembler::cur() {
    if (currentFrame_ < 0) throw std::runtime_error("MoarVmAssembler: no frame is open");
    return frames_[static_cast<size_t>(currentFrame_)];
}

int MoarVmAssembler::internString(const std::string &s) {
    auto it = stringIndex_.find(s);
    if (it != stringIndex_.end()) return it->second;
    int idx = static_cast<int>(strings_.size());
    strings_.push_back(s);
    stringIndex_[s] = idx;
    return idx;
}

int MoarVmAssembler::internCallsite(const std::vector<uint8_t> &argFlags) {
    for (uint8_t f : argFlags) {
        if (f != kArgObj && f != kArgInt) throw std::runtime_error("MoarVmAssembler: unsupported callsite flag");
    }
    for (size_t i = 0; i < callsites_.size(); i++) {
        if (callsites_[i] == argFlags) return static_cast<int>(i);
    }
    callsites_.push_back(argFlags);
    return static_cast<int>(callsites_.size() - 1);
}

int MoarVmAssembler::beginFrame(const std::string &name) {
    if (currentFrame_ != -1) throw std::runtime_error("MoarVmAssembler: frame begun while another is open");
    currentFrame_ = static_cast<int>(frames_.size());
    frames_.push_back(Frame{name, {}, {}, {}, {}, {}});
    frames_.back().listing = "; frame " + std::to_string(currentFrame_) + " '" + name + "'\n";
    return currentFrame_;
}

int MoarVmAssembler::addLocal(LocalType type) {
    cur().locals.push_back(type);
    return static_cast<int>(cur().locals.size() - 1);
}

int MoarVmAssembler::newLabel() { return nextLabelId_++; }

void MoarVmAssembler::placeLabel(int labelId) {
    Frame &f = cur();
    if (f.labelOffsets.count(labelId)) throw std::runtime_error("MoarVmAssembler: label placed twice");
    f.labelOffsets[labelId] = f.bytecode.size();
    f.listing += "L" + std::to_string(labelId) + ":\n";
}

void MoarVmAssembler::endFrame() {
    Frame &f = cur();
    for (const auto &[byteOffset, labelId] : f.labelFixups) {
        auto it = f.labelOffsets.find(labelId);
        if (it == f.labelOffsets.end()) throw std::runtime_error("MoarVmAssembler: label never placed");
        uint32_t target = static_cast<uint32_t>(it->second);
        f.bytecode[byteOffset] = static_cast<char>(target & 0xFF);
        f.bytecode[byteOffset + 1] = static_cast<char>((target >> 8) & 0xFF);
        f.bytecode[byteOffset + 2] = static_cast<char>((target >> 16) & 0xFF);
        f.bytecode[byteOffset + 3] = static_cast<char>((target >> 24) & 0xFF);
    }
    std::string locals = ";   locals:";
    for (size_t i = 0; i < f.locals.size(); i++) locals += " r" + std::to_string(i) + ":" + typeName(f.locals[i]);
    f.listing += locals + "\n";
    currentFrame_ = -1;
}

void MoarVmAssembler::checkReg(const OpInfo &op, int64_t reg, LocalType want) {
    const Frame &f = cur();
    if (reg < 0 || static_cast<size_t>(reg) >= f.locals.size()) {
        throw std::runtime_error(std::string("MoarVmAssembler: ") + op.name + ": register r" + std::to_string(reg) +
                                 " is not a local of this frame");
    }
    LocalType got = f.locals[static_cast<size_t>(reg)];
    if (got != want) {
        throw std::runtime_error(std::string("MoarVmAssembler: ") + op.name + ": register r" + std::to_string(reg) +
                                 " is " + typeName(got) + ", operand needs " + typeName(want));
    }
}

void MoarVmAssembler::emit(const std::string &opName, const std::vector<int64_t> &operands) {
    const OpInfo *op = findOp(opName);
    if (!op) throw std::runtime_error("MoarVmAssembler: unknown or unsupported op '" + opName + "'");
    if (opName == "dispatch_i") {
        throw std::runtime_error("MoarVmAssembler: dispatch_i takes argument registers - use emitDispatchI");
    }
    if (operands.size() != op->operands.size()) {
        throw std::runtime_error("MoarVmAssembler: " + opName + " takes " + std::to_string(op->operands.size()) +
                                 " operand(s), got " + std::to_string(operands.size()));
    }
    Frame &f = cur();
    bool haveAny = false;
    LocalType anyType = LocalType::Int64;
    for (size_t i = 0; i < operands.size(); i++) {
        if (op->operands[i] == O::WAny || op->operands[i] == O::RAny) {
            int64_t r = operands[i];
            if (r < 0 || static_cast<size_t>(r) >= f.locals.size()) {
                throw std::runtime_error("MoarVmAssembler: " + opName + ": register r" + std::to_string(r) +
                                         " is not a local of this frame");
            }
            LocalType t = f.locals[static_cast<size_t>(r)];
            if (haveAny && t != anyType) {
                throw std::runtime_error("MoarVmAssembler: " + opName + ": operands have different types (" +
                                         typeName(anyType) + " vs " + typeName(t) + ")");
            }
            haveAny = true;
            anyType = t;
        }
    }

    write16(f.bytecode, op->code);
    std::string text = std::string("    ") + op->name;
    for (size_t i = 0; i < operands.size(); i++) {
        int64_t v = operands[i];
        std::string shown;
        switch (op->operands[i]) {
            case O::WInt:
            case O::RInt:
                checkReg(*op, v, LocalType::Int64);
                break;
            case O::WUInt:
            case O::RUInt:
                checkReg(*op, v, LocalType::UInt64);
                break;
            case O::WStr:
            case O::RStr:
                checkReg(*op, v, LocalType::Str);
                break;
            case O::WObj:
            case O::RObj:
                checkReg(*op, v, LocalType::Obj);
                break;
            default:
                break;
        }
        switch (op->operands[i]) {
            case O::WInt:
            case O::RInt:
            case O::WUInt:
            case O::RUInt:
            case O::WStr:
            case O::RStr:
            case O::WObj:
            case O::RObj:
            case O::WAny:
            case O::RAny:
                write16(f.bytecode, static_cast<uint16_t>(v));
                shown = "r" + std::to_string(v);
                break;
            case O::Lit16:
                if (v < -32768 || v > 32767) {
                    throw std::runtime_error("MoarVmAssembler: " + opName + ": " + std::to_string(v) +
                                             " doesn't fit a 16-bit immediate");
                }
                write16(f.bytecode, static_cast<uint16_t>(static_cast<int16_t>(v)));
                shown = std::to_string(v);
                break;
            case O::Lit32:
                if (v < INT32_MIN || v > INT32_MAX) {
                    throw std::runtime_error("MoarVmAssembler: " + opName + ": " + std::to_string(v) +
                                             " doesn't fit a 32-bit immediate");
                }
                write32(f.bytecode, static_cast<uint32_t>(static_cast<int32_t>(v)));
                shown = std::to_string(v);
                break;
            case O::Lit64:
                write32(f.bytecode, static_cast<uint32_t>(static_cast<uint64_t>(v) & 0xFFFFFFFFu));
                write32(f.bytecode, static_cast<uint32_t>(static_cast<uint64_t>(v) >> 32));
                shown = std::to_string(v);
                break;
            case O::StrIdx:
                if (v < 0 || static_cast<size_t>(v) >= strings_.size()) {
                    throw std::runtime_error("MoarVmAssembler: " + opName + ": string index " + std::to_string(v) +
                                             " was never interned");
                }
                write32(f.bytecode, static_cast<uint32_t>(v));
                shown = "\"" + strings_[static_cast<size_t>(v)] + "\"";
                break;
            case O::Ins:
                if (v < 0 || v >= nextLabelId_) {
                    throw std::runtime_error("MoarVmAssembler: " + opName + ": label " + std::to_string(v) +
                                             " was never created");
                }
                f.labelFixups.push_back({f.bytecode.size(), static_cast<int>(v)});
                write32(f.bytecode, 0);
                shown = "L" + std::to_string(v);
                break;
            case O::Coderef:
                if (v < 0 || v > 0xFFFF) throw std::runtime_error("MoarVmAssembler: " + opName + ": bad frame index");
                write16(f.bytecode, static_cast<uint16_t>(v));
                shown = "frame" + std::to_string(v);
                break;
            case O::Callsite:
                write16(f.bytecode, static_cast<uint16_t>(v));
                shown = "cs" + std::to_string(v);
                break;
        }
        text += (i == 0 ? " " : ", ") + shown;
    }
    f.listing += text + "\n";
}

void MoarVmAssembler::emitCheckarity(int16_t minArgs, int16_t maxArgs) { emit("checkarity", {minArgs, maxArgs}); }

void MoarVmAssembler::emitConstI64(int dst, int64_t value) {
    if (value >= INT16_MIN && value <= INT16_MAX) {
        emit("const_i64_16", {dst, value});
    } else if (value >= INT32_MIN && value <= INT32_MAX) {
        emit("const_i64_32", {dst, value});
    } else {
        emit("const_i64", {dst, value});
    }
}

void MoarVmAssembler::emitConstStr(int dst, int strIdx) { emit("const_s", {dst, strIdx}); }
void MoarVmAssembler::emitSet(int dst, int src) { emit("set", {dst, src}); }
void MoarVmAssembler::emitGoto(int labelId) { emit("goto", {labelId}); }
void MoarVmAssembler::emitIfI(int cond, int labelId) { emit("if_i", {cond, labelId}); }
void MoarVmAssembler::emitUnlessI(int cond, int labelId) { emit("unless_i", {cond, labelId}); }

void MoarVmAssembler::emitBinOp(int opcode, int dst, int a, int b) {
    const OpInfo *op = findOp(static_cast<uint16_t>(opcode));
    if (!op || op->operands.size() != 3 || !isWriteReg(op->operands[0]) || !isReadReg(op->operands[1]) ||
        !isReadReg(op->operands[2])) {
        throw std::runtime_error("MoarVmAssembler: op " + std::to_string(opcode) + " is not a three-register op");
    }
    emit(op->name, {dst, a, b});
}

void MoarVmAssembler::emitUnOp(int opcode, int dst, int src) {
    const OpInfo *op = findOp(static_cast<uint16_t>(opcode));
    if (!op || op->operands.size() != 2 || !isWriteReg(op->operands[0]) || !isReadReg(op->operands[1]) ||
        op->operands[0] == O::WAny) {
        throw std::runtime_error("MoarVmAssembler: op " + std::to_string(opcode) + " is not a two-register op");
    }
    emit(op->name, {dst, src});
}

void MoarVmAssembler::emitParamRpI(int dst, int16_t paramIndex) { emit("param_rp_i", {dst, paramIndex}); }
void MoarVmAssembler::emitParamRpO(int dst, int16_t paramIndex) { emit("param_rp_o", {dst, paramIndex}); }
void MoarVmAssembler::emitGetCode(int dst, int calleeFrameIdx) { emit("getcode", {dst, calleeFrameIdx}); }
void MoarVmAssembler::emitReturnI(int src) { emit("return_i", {src}); }
void MoarVmAssembler::emitReturnVoid() { emit("return", {}); }
void MoarVmAssembler::emitSay(int strReg) { emit("say", {strReg}); }
void MoarVmAssembler::emitExit(int codeReg) { emit("exit", {codeReg}); }

void MoarVmAssembler::emitDispatchI(int dst, const std::string &dispatcherName, int callsiteIdx,
                                    const std::vector<int> &argRegs) {
    const std::string opName = "dispatch_i";
    if (callsiteIdx < 0 || static_cast<size_t>(callsiteIdx) >= callsites_.size()) {
        throw std::runtime_error("MoarVmAssembler: " + opName + ": callsite " + std::to_string(callsiteIdx) +
                                 " was never interned");
    }
    const std::vector<uint8_t> &flags = callsites_[static_cast<size_t>(callsiteIdx)];
    if (flags.size() != argRegs.size()) {
        throw std::runtime_error("MoarVmAssembler: " + opName + ": callsite has " + std::to_string(flags.size()) +
                                 " argument(s), got " + std::to_string(argRegs.size()) + " register(s)");
    }
    const OpInfo &op = *findOp(opName);
    checkReg(op, dst, LocalType::Int64);
    for (size_t i = 0; i < argRegs.size(); i++) {
        checkReg(op, argRegs[i], flags[i] == kArgObj ? LocalType::Obj : LocalType::Int64);
    }
    int nameIdx = internString(dispatcherName);
    Frame &f = cur();
    write16(f.bytecode, op.code);
    std::string text = std::string("    ") + op.name + " r" + std::to_string(dst) + ", ";
    write16(f.bytecode, static_cast<uint16_t>(dst));
    write32(f.bytecode, static_cast<uint32_t>(nameIdx));
    write16(f.bytecode, static_cast<uint16_t>(callsiteIdx));
    text += "\"" + dispatcherName + "\", cs" + std::to_string(callsiteIdx);
    for (int r : argRegs) {
        write16(f.bytecode, static_cast<uint16_t>(r));
        text += ", r" + std::to_string(r);
    }
    f.listing += text + "\n";
}

void MoarVmAssembler::emitAtposI(int dst, int arrayReg, int indexReg) { emit("atpos_i", {dst, arrayReg, indexReg}); }
void MoarVmAssembler::emitBindposI(int arrayReg, int indexReg, int valueReg) {
    emit("bindpos_i", {arrayReg, indexReg, valueReg});
}
void MoarVmAssembler::emitAtposO(int dst, int arrayReg, int indexReg) { emit("atpos_o", {dst, arrayReg, indexReg}); }
void MoarVmAssembler::emitBindposO(int arrayReg, int indexReg, int valueReg) {
    emit("bindpos_o", {arrayReg, indexReg, valueReg});
}
void MoarVmAssembler::emitCreate(int dst, int typeReg) { emit("create", {dst, typeReg}); }
void MoarVmAssembler::emitBootIntArray(int dst) { emit("bootintarray", {dst}); }
void MoarVmAssembler::emitBootArray(int dst) { emit("bootarray", {dst}); }

void MoarVmAssembler::setMainFrame(int frameIdx) { mainFrame_ = frameIdx; }

std::string MoarVmAssembler::finish() {
    if (currentFrame_ != -1) throw std::runtime_error("MoarVmAssembler: a frame was never ended");
    if (mainFrame_ < 0 || static_cast<size_t>(mainFrame_) >= frames_.size()) {
        throw std::runtime_error("MoarVmAssembler: no main frame set");
    }
    if (strings_.empty() || strings_[0] != "") {
        throw std::runtime_error("MoarVmAssembler: string heap entry 0 must be the empty string");
    }

    std::vector<std::pair<int, int>> frameStrings;  // {cuuid, name}
    for (size_t i = 0; i < frames_.size(); i++) {
        int cuuid = internString("rcc-frame-" + std::to_string(i));
        frameStrings.push_back({cuuid, internString(frames_[i].name)});
    }

    std::string stringsHeap;
    for (const auto &s : strings_) {
        write32(stringsHeap, (static_cast<uint32_t>(s.size()) << 1) | 1u);
        stringsHeap += s;
        while (stringsHeap.size() % 4 != 0) stringsHeap.push_back('\0');
    }

    std::string framesData;
    std::string bytecodeSeg;
    for (size_t i = 0; i < frames_.size(); i++) {
        const Frame &f = frames_[i];
        uint32_t bcOffset = static_cast<uint32_t>(bytecodeSeg.size());
        bytecodeSeg += f.bytecode;

        write32(framesData, bcOffset);
        write32(framesData, static_cast<uint32_t>(f.bytecode.size()));
        write32(framesData, static_cast<uint32_t>(f.locals.size()));
        write32(framesData, 0);  // num lexicals
        write32(framesData, static_cast<uint32_t>(frameStrings[i].first));
        write32(framesData, static_cast<uint32_t>(frameStrings[i].second));
        write16(framesData, static_cast<uint16_t>(i));  // outer = self (no closures)
        write32(framesData, 0);                         // annotation offset
        write32(framesData, 0);                         // num annotations
        write32(framesData, 0);                         // num handlers
        write16(framesData, 0);                         // frame flag bits
        write16(framesData, 0);                         // num static lex entries
        write32(framesData, 0);                         // code obj SC dep idx+1
        write32(framesData, 0);                         // SC object idx
        write32(framesData, 0);                         // num local debug name mappings
        for (LocalType t : f.locals) write16(framesData, static_cast<uint16_t>(t));
    }

    std::string callsitesData;
    for (const auto &flags : callsites_) {
        write16(callsitesData, static_cast<uint16_t>(flags.size()));
        for (uint8_t b : flags) callsitesData.push_back(static_cast<char>(b));
        if (flags.size() % 2 != 0) callsitesData.push_back('\0');
    }

    uint32_t stringsOff = kHeaderSize;
    uint32_t framesOff = stringsOff + static_cast<uint32_t>(stringsHeap.size());
    uint32_t callsitesOff = framesOff + static_cast<uint32_t>(framesData.size());
    uint32_t bytecodeOff = callsitesOff + static_cast<uint32_t>(callsitesData.size());
    uint32_t annotOff = bytecodeOff + static_cast<uint32_t>(bytecodeSeg.size());

    std::string header;
    header += "MOARVM\r\n";
    write32(header, kBytecodeVersion);
    write32(header, 0);
    write32(header, 0);  // sc deps
    write32(header, 0);
    write32(header, 0);  // extops
    write32(header, framesOff);
    write32(header, static_cast<uint32_t>(frames_.size()));
    write32(header, callsitesOff);
    write32(header, static_cast<uint32_t>(callsites_.size()));
    write32(header, stringsOff);
    write32(header, static_cast<uint32_t>(strings_.size()));
    write32(header, 0);
    write32(header, 0);  // sc data
    write32(header, bytecodeOff);
    write32(header, static_cast<uint32_t>(bytecodeSeg.size()));
    write32(header, annotOff);
    write32(header, 0);  // annotation
    write32(header, 0);  // HLL name -> string 0, the required empty string
    write32(header, static_cast<uint32_t>(mainFrame_ + 1));  // mainline
    write32(header, static_cast<uint32_t>(mainFrame_ + 1));  // main
    write32(header, 0);                                      // load
    write32(header, 0);                                      // deserialize

    return header + stringsHeap + framesData + callsitesData + bytecodeSeg;
}

}  // namespace rcc
