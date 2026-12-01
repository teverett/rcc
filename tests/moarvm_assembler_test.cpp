// Checks MoarVmAssembler against tests/isa/moarvm.txt: every op it can emit is in the manifest
// with the same number, every manifest example encodes to exactly the listed bytes, every
// REJECT op is refused, and malformed emits fail with an error. When `moar` is on PATH, every
// example is also laid out in a real .moarvm file and decoded back by `moar --dump`.
#include "codegen/moarvm/MoarVmAssembler.h"

#include <unistd.h>

#include <array>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using rcc::MoarVmAssembler;
using LT = MoarVmAssembler::LocalType;

namespace {

int failures = 0;
int passes = 0;

void check(bool ok, const std::string &what) {
    if (ok) {
        passes++;
    } else {
        failures++;
        std::cerr << "FAIL " << what << '\n';
    }
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t");
    size_t e = s.find_last_not_of(" \t\r");
    return b == std::string::npos ? "" : s.substr(b, e - b + 1);
}

std::vector<std::string> splitTop(const std::string &s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    for (char c : s) {
        if (c == '[') depth++;
        if (c == ']') depth--;
        if (c == sep && depth == 0) {
            out.push_back(trim(cur));
            cur.clear();
        } else {
            cur += c;
        }
    }
    out.push_back(trim(cur));
    return out;
}

std::string hex(const std::string &bytes) {
    std::string out;
    char buf[4];
    for (unsigned char b : bytes) {
        std::snprintf(buf, sizeof buf, "%02X", b);
        if (!out.empty()) out += ' ';
        out += buf;
    }
    return out;
}

struct Entry {
    int line;
    std::string op;
    int number;
    std::vector<std::string> sig;      // "w int64", "lit ins", ...
    std::vector<std::string> example;  // "r1", "s1", "cs0[obj,int]", "L", "f0", "7"
    std::string bytes;
};

struct Manifest {
    std::vector<Entry> entries;
    std::vector<std::pair<std::string, int>> rejects;
};

Manifest readManifest(const std::string &path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("can't open " + path);
    Manifest m;
    std::string line;
    int lineno = 0;
    while (std::getline(in, line)) {
        lineno++;
        std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;
        std::vector<std::string> cols = splitTop(t, '|');
        if (cols[0] == "REJECT-GROUP") continue;
        if (cols[0] == "REJECT") {
            m.rejects.push_back({cols.at(1), std::stoi(cols.at(2))});
            continue;
        }
        if (cols.size() != 6) throw std::runtime_error(path + ":" + std::to_string(lineno) + ": expected 6 columns");
        Entry e;
        e.line = lineno;
        e.op = cols[0];
        e.number = std::stoi(cols[1]);
        if (cols[2] != "-") e.sig = splitTop(cols[2], ',');
        if (cols[4] != "-") e.example = splitTop(cols[4], ',');
        e.bytes = cols[5];
        m.entries.push_back(e);
    }
    return m;
}

LT typeOf(const std::string &sigOperand) {
    if (sigOperand.find("uint64") != std::string::npos) return LT::UInt64;
    if (sigOperand.find("str") != std::string::npos) return LT::Str;
    if (sigOperand.find("obj") != std::string::npos) return LT::Obj;
    return LT::Int64;
}

std::vector<uint8_t> callsiteFlags(const std::string &cs) {
    std::vector<uint8_t> flags;
    std::string inner = cs.substr(cs.find('[') + 1);
    inner.pop_back();
    for (const std::string &f : splitTop(inner, ',')) {
        flags.push_back(f == "obj" ? MoarVmAssembler::kArgObj : MoarVmAssembler::kArgInt);
    }
    return flags;
}

// Builds one frame in `as` holding just entry `e` and returns that frame's bytecode.
std::string assembleEntry(MoarVmAssembler &as, const Entry &e, bool addReturn) {
    std::map<int, LT> regTypes;
    std::vector<uint8_t> flags;
    for (size_t i = 0; i < e.example.size(); i++) {
        const std::string &a = e.example[i];
        if (a.size() > 1 && a[0] == 'r' && std::isdigit(static_cast<unsigned char>(a[1]))) {
            LT t = LT::Int64;
            if (i < e.sig.size()) {
                t = typeOf(e.sig[i]);
            } else if (!flags.empty()) {
                t = flags.at(i - e.sig.size()) == MoarVmAssembler::kArgObj ? LT::Obj : LT::Int64;
            }
            regTypes[std::stoi(a.substr(1))] = t;
        } else if (a.rfind("cs", 0) == 0) {
            flags = callsiteFlags(a);
        }
    }
    as.internString("");
    as.internString("lang-call");
    int frame = as.beginFrame(e.op);
    int maxReg = regTypes.empty() ? 0 : regTypes.rbegin()->first;
    for (int r = 0; r <= maxReg; r++) {
        auto it = regTypes.find(r);
        as.addLocal(it == regTypes.end() ? LT::Int64 : it->second);
    }
    int label = as.newLabel();
    as.placeLabel(label);
    std::vector<int64_t> operands;
    std::vector<int> argRegs;
    int cs = -1;
    for (size_t i = 0; i < e.example.size(); i++) {
        const std::string &a = e.example[i];
        int64_t v;
        if (a == "L") {
            v = label;
        } else if (a.rfind("cs", 0) == 0) {
            cs = as.internCallsite(flags);
            v = cs;
        } else if (a[0] == 'r' || a[0] == 's' || a[0] == 'f') {
            v = std::stoll(a.substr(1));
        } else {
            v = std::stoll(a);
        }
        if (i < e.sig.size()) {
            operands.push_back(v);
        } else {
            argRegs.push_back(static_cast<int>(v));
        }
    }
    if (e.op == "dispatch_i") {
        as.emitDispatchI(static_cast<int>(operands[0]), "lang-call", cs, argRegs);
    } else {
        as.emit(e.op, operands);
    }
    std::string bytes = as.frameBytecode(frame);
    if (addReturn) as.emitReturnVoid();
    as.endFrame();
    return bytes;
}

void testTableMatchesManifest(const Manifest &m) {
    std::map<std::string, int> manifestOps;
    for (const Entry &e : m.entries) manifestOps[e.op] = e.number;
    for (const auto &op : MoarVmAssembler::ops()) {
        auto it = manifestOps.find(op.name);
        check(it != manifestOps.end(), std::string("table op ") + op.name + " has a manifest entry");
        if (it != manifestOps.end()) {
            check(it->second == op.code, std::string("table op ") + op.name + " number matches manifest");
        }
    }
    for (const auto &[name, number] : manifestOps) {
        const auto *op = MoarVmAssembler::findOp(name);
        check(op != nullptr && op->code == number, "manifest op " + name + " is in the assembler's table");
    }
    for (const auto &[name, number] : m.rejects) {
        check(MoarVmAssembler::findOp(name) == nullptr, "REJECT op " + name + " is not in the table");
        check(MoarVmAssembler::findOp(static_cast<uint16_t>(number)) == nullptr,
              "REJECT op number " + std::to_string(number) + " is not in the table");
        MoarVmAssembler as;
        as.internString("");
        as.beginFrame("reject");
        as.addLocal(LT::Int64);
        bool threw = false;
        try {
            as.emit(name, {0});
        } catch (const std::runtime_error &ex) {
            threw = std::string(ex.what()).find("unknown or unsupported op '" + name + "'") != std::string::npos;
        }
        check(threw, "REJECT op " + name + " is refused by emit()");
    }
}

void testEncodings(const Manifest &m) {
    for (const Entry &e : m.entries) {
        MoarVmAssembler as;
        std::string got;
        try {
            got = hex(assembleEntry(as, e, false));
        } catch (const std::exception &ex) {
            check(false, "line " + std::to_string(e.line) + " " + e.op + ": " + ex.what());
            continue;
        }
        check(got == e.bytes,
              "line " + std::to_string(e.line) + " " + e.op + ": got " + got + ", expected " + e.bytes);
    }
}

void testConstSelection() {
    struct Case {
        int64_t value;
        const char *op;
    };
    for (const Case &c : {Case{0, "const_i64_16"}, Case{-32768, "const_i64_16"}, Case{32767, "const_i64_16"},
                          Case{32768, "const_i64_32"}, Case{-32769, "const_i64_32"},
                          Case{2147483647, "const_i64_32"}, Case{-2147483648LL, "const_i64_32"},
                          Case{2147483648LL, "const_i64"}, Case{-2147483649LL, "const_i64"}}) {
        MoarVmAssembler as;
        as.internString("");
        as.beginFrame("c");
        as.addLocal(LT::Int64);
        as.emitConstI64(0, c.value);
        uint16_t code = static_cast<uint16_t>(static_cast<uint8_t>(as.frameBytecode(0)[0]) |
                                              (static_cast<uint8_t>(as.frameBytecode(0)[1]) << 8));
        check(code == MoarVmAssembler::findOp(c.op)->code,
              "emitConstI64(" + std::to_string(c.value) + ") picks " + c.op);
    }
}

void expectThrow(const std::string &what, const std::string &needle, const std::function<void(MoarVmAssembler &)> &f) {
    MoarVmAssembler as;
    as.internString("");
    as.beginFrame("bad");
    as.addLocal(LT::Int64);
    as.addLocal(LT::Obj);
    as.addLocal(LT::Str);
    as.addLocal(LT::UInt64);
    try {
        f(as);
    } catch (const std::runtime_error &ex) {
        std::string msg = ex.what();
        check(msg.find(needle) != std::string::npos, what + ": error '" + msg + "' mentions '" + needle + "'");
        return;
    }
    check(false, what + ": expected an error");
}

void testErrors() {
    expectThrow("int op on an obj register", "r1 is obj, operand needs int64",
                [](MoarVmAssembler &as) { as.emit("add_i", {0, 1, 0}); });
    expectThrow("uint op on an int register", "r0 is int64, operand needs uint64",
                [](MoarVmAssembler &as) { as.emit("div_u", {3, 0, 3}); });
    expectThrow("set across types", "operands have different types",
                [](MoarVmAssembler &as) { as.emit("set", {0, 1}); });
    expectThrow("register past the frame's locals", "r9 is not a local of this frame",
                [](MoarVmAssembler &as) { as.emit("neg_i", {0, 9}); });
    expectThrow("unknown op", "unknown or unsupported op 'frobnicate'",
                [](MoarVmAssembler &as) { as.emit("frobnicate", {}); });
    expectThrow("wrong operand count", "add_i takes 3 operand(s), got 2",
                [](MoarVmAssembler &as) { as.emit("add_i", {0, 0}); });
    expectThrow("16-bit immediate out of range", "40000 doesn't fit a 16-bit immediate",
                [](MoarVmAssembler &as) { as.emit("const_i64_16", {0, 40000}); });
    expectThrow("32-bit immediate out of range", "doesn't fit a 32-bit immediate",
                [](MoarVmAssembler &as) { as.emit("const_i64_32", {0, 4294967296LL}); });
    expectThrow("string never interned", "string index 5 was never interned",
                [](MoarVmAssembler &as) { as.emit("const_s", {2, 5}); });
    expectThrow("label never created", "label 7 was never created",
                [](MoarVmAssembler &as) { as.emit("goto", {7}); });
    expectThrow("label never placed", "label never placed", [](MoarVmAssembler &as) {
        as.emitGoto(as.newLabel());
        as.endFrame();
    });
    expectThrow("label placed twice", "label placed twice", [](MoarVmAssembler &as) {
        int l = as.newLabel();
        as.placeLabel(l);
        as.placeLabel(l);
    });
    expectThrow("binop opcode that isn't three registers", "is not a three-register op",
                [](MoarVmAssembler &as) { as.emitBinOp(294, 1, 0, 0); });
    expectThrow("unop opcode that isn't two registers", "is not a two-register op",
                [](MoarVmAssembler &as) { as.emitUnOp(141, 0, 0); });
    expectThrow("dispatch_i through emit()", "use emitDispatchI",
                [](MoarVmAssembler &as) { as.emit("dispatch_i", {0, 0, 0}); });
    expectThrow("dispatch argument count", "callsite has 2 argument(s), got 1 register(s)", [](MoarVmAssembler &as) {
        int cs = as.internCallsite({MoarVmAssembler::kArgObj, MoarVmAssembler::kArgInt});
        as.emitDispatchI(0, "lang-call", cs, {1});
    });
    expectThrow("dispatch argument type", "r0 is int64, operand needs obj", [](MoarVmAssembler &as) {
        int cs = as.internCallsite({MoarVmAssembler::kArgObj});
        as.emitDispatchI(0, "lang-call", cs, {0});
    });
    expectThrow("callsite never interned", "callsite 3 was never interned",
                [](MoarVmAssembler &as) { as.emitDispatchI(0, "lang-call", 3, {}); });
    expectThrow("nested frame", "frame begun while another is open",
                [](MoarVmAssembler &as) { as.beginFrame("inner"); });
    expectThrow("finish with an open frame", "a frame was never ended", [](MoarVmAssembler &as) {
        as.setMainFrame(0);
        as.finish();
    });
}

void testListing() {
    MoarVmAssembler as;
    as.internString("");
    as.beginFrame("demo");
    int a = as.addLocal(LT::Int64);
    int b = as.addLocal(LT::Int64);
    int l = as.newLabel();
    as.placeLabel(l);
    as.emitConstI64(a, 5);
    as.emitBinOp(63, b, a, a);
    as.emitIfI(b, l);
    as.emitReturnI(b);
    as.endFrame();
    const std::string &lst = as.listing(0);
    check(lst.find("; frame 0 'demo'") != std::string::npos, "listing names the frame");
    check(lst.find("    const_i64_16 r0, 5\n    add_i r1, r0, r0\n    if_i r1, L0\n    return_i r1\n") !=
              std::string::npos,
          "listing shows each op with its operands, in order");
    check(lst.find(";   locals: r0:int64 r1:int64") != std::string::npos, "listing shows the frame's locals");
}

bool moarAvailable() { return std::system("moar --version > /dev/null 2>&1") == 0; }

std::string runCapture(const std::string &cmd) {
    std::string out;
    FILE *p = popen(cmd.c_str(), "r");
    if (!p) return out;
    std::array<char, 4096> buf;
    size_t n;
    while ((n = fread(buf.data(), 1, buf.size(), p)) > 0) out.append(buf.data(), n);
    pclose(p);
    return out;
}

// One frame per manifest entry (the entry's op, then `return`) in one real .moarvm file, decoded
// by `moar --dump`: each frame's first instruction must be that entry's op, and the op after it
// `return` - which also confirms MoarVM agrees on the encoded operand lengths.
void testMoarDump(const Manifest &m) {
    if (!moarAvailable()) {
        std::cout << "SKIP moar --dump decoding (moar not on PATH)\n";
        return;
    }
    MoarVmAssembler as;
    std::vector<std::string> names;
    for (const Entry &e : m.entries) {
        assembleEntry(as, e, true);
        names.push_back(e.op);
    }
    as.setMainFrame(0);
    std::string bytes = as.finish();
    char path[] = "/tmp/rcc_moarvm_asm_test_XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0) throw std::runtime_error("mkstemp failed");
    std::ofstream(path, std::ios::binary).write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    close(fd);
    std::string dump = runCapture(std::string("moar --dump '") + path + "' 2>&1");
    std::remove(path);

    std::vector<std::vector<std::string>> frameOps;
    std::istringstream in(dump);
    std::string line;
    bool inInstructions = false;
    while (std::getline(in, line)) {
        std::string t = trim(line);
        if (t.rfind("Frame_", 0) == 0) {
            frameOps.emplace_back();
            inInstructions = false;
        } else if (t == "Instructions :") {
            inInstructions = true;
        } else if (inInstructions && !t.empty() && std::isdigit(static_cast<unsigned char>(t[0]))) {
            std::istringstream ws(t);
            std::string offset, mnemonic;
            ws >> offset >> mnemonic;
            frameOps.back().push_back(mnemonic);
        }
    }
    check(frameOps.size() == names.size(),
          "moar --dump shows " + std::to_string(names.size()) + " frames (got " + std::to_string(frameOps.size()) + ")");
    for (size_t i = 0; i < names.size() && i < frameOps.size(); i++) {
        bool ok = frameOps[i].size() == 2 && frameOps[i][0] == names[i] && frameOps[i][1] == "return";
        std::string got;
        for (const auto &s : frameOps[i]) got += s + " ";
        check(ok, "moar --dump decodes line " + std::to_string(m.entries[i].line) + " as '" + names[i] +
                      " return' (got '" + got + "')");
    }
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifestPath = argc > 1 ? argv[1] : "tests/isa/moarvm.txt";
    Manifest m;
    try {
        m = readManifest(manifestPath);
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
    testTableMatchesManifest(m);
    testEncodings(m);
    testConstSelection();
    testErrors();
    testListing();
    testMoarDump(m);
    if (failures > 0) {
        std::cerr << failures << " failure(s), " << passes << " passed\n";
        return 1;
    }
    std::cout << "all moarvm_assembler_test checks passed (" << passes << " checks, " << m.entries.size()
              << " manifest entries, " << m.rejects.size() << " rejects)\n";
    return 0;
}
