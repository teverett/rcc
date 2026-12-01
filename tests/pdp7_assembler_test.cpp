#include "codegen/pdp7/Pdp7Assembler.h"

#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string &message) {
    if (!condition) throw std::runtime_error(message);
}

std::vector<std::string> failures;

void collect(const std::function<void()> &check) {
    try {
        check();
    } catch (const std::runtime_error &e) {
        failures.push_back(e.what());
    }
}

std::string trim(const std::string &s) {
    size_t b = s.find_first_not_of(" \t");
    size_t e = s.find_last_not_of(" \t\r");
    return b == std::string::npos ? "" : s.substr(b, e - b + 1);
}

std::vector<std::string> split(const std::string &s, const std::string &sep) {
    std::vector<std::string> out;
    size_t pos = 0;
    while (true) {
        size_t next = s.find(sep, pos);
        out.push_back(s.substr(pos, next == std::string::npos ? std::string::npos : next - pos));
        if (next == std::string::npos) break;
        pos = next + sep.size();
    }
    return out;
}

// The octal words of an `--format=a7out` listing ("addr: word\tsource" lines), in address order.
std::string listedWords(const std::string &asmText) {
    std::istringstream in(rcc::assemblePdp7(asmText, rcc::Pdp7OutputFormat::A7Out));
    std::string line, words;
    while (std::getline(in, line)) {
        if (line.size() < 14 || line[6] != ':') continue;
        if (!words.empty()) words += " ";
        words += line.substr(8, 6);
    }
    return words;
}

void expectWords(const std::string &asmText, const std::string &want, const std::string &label) {
    std::string got = listedWords(asmText);
    require(got == want, label + ": got '" + got + "', expected '" + want + "'");
}

void expectError(const std::string &asmText, const std::string &needle, const std::string &label,
                 rcc::Pdp7OutputFormat format = rcc::Pdp7OutputFormat::A7Out, bool allowExternal = false) {
    try {
        rcc::assemblePdp7(asmText, format, allowExternal);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/pdp7.txt: `mnemonic | form | variant | real syntax | example... | word(s)`, where
// the example's lines are separated by " | " and a rejected entry's last field is `REJECT <error text>`.
int testManifest(const std::string &path, int &rejected) {
    std::ifstream in(path);
    require(in.good(), "can't open manifest " + path);
    std::string raw;
    int checked = 0;
    while (std::getline(in, raw)) {
        if (trim(raw).empty() || trim(raw)[0] == '#') continue;
        std::vector<std::string> parts = split(raw, " | ");
        require(parts.size() >= 6, "malformed manifest line: " + raw);
        std::string asmText;
        for (size_t i = 4; i + 1 < parts.size(); i++) asmText += trim(parts[i]) + "\n";
        std::string last = trim(parts.back());
        std::string label = "manifest '" + trim(raw) + "'";
        if (last.rfind("REJECT", 0) == 0) {
            collect([&] { expectError(asmText, last.size() > 7 ? last.substr(7) : "", label); });
            rejected++;
            continue;
        }
        collect([&] { expectWords(asmText, last, label); });
        checked++;
    }
    if (!failures.empty()) {
        std::string msg = std::to_string(failures.size()) + " manifest entries failed:";
        for (const auto &f : failures) msg += "\n  " + f;
        throw std::runtime_error(msg);
    }
    require(checked >= 156, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 67, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

// Every step count 0-077 lands in bits 12-17 of each EAE shift.
void testStepCounts() {
    const std::pair<const char *, unsigned> shifts[] = {{"lrs", 0640500}, {"lrss", 0660500}, {"lls", 0640600},
                                                        {"llss", 0660600}, {"als", 0640700}, {"alss", 0660700}};
    for (const auto &[name, base] : shifts) {
        for (unsigned n = 0; n <= 077; n++) {
            char want[8];
            std::snprintf(want, sizeof(want), "%06o", base | n);
            expectWords(std::string(name) + " " + std::to_string(n) + "\n", want, std::string(name) + " count");
        }
    }
}

void testRelocatableAddresses() {
    expectWords("jmp i cell\ncell: 0100\n", "630001 000100", "forward indirect at the base");
    expectWords("lac x+1\nx: 5\n6\n", "210002 000005 000006", "address arithmetic");
    expectWords("n = 3\nlrs n\n", "640503", "equated step count");
    expectWords("lac 0x10\n", "200020", "hex address");
    expectWords("x = jmp i 020\nx\n", "620020", "equated instruction word");
    expectWords("law x\nx: 0\n", "770001 000000", "law with a label");
}

void testErrorLines() {
    expectError("__asmline 12\n   cla\n   lda 5\n__asmline 0\n", "line 13: asm { ... }: unknown instruction 'lda' in 'lda 5'",
                "C source line of an asm error");
    expectError("__asmline 7\n   lrs 0100\n__asmline 0\n",
                "line 7: asm { ... }: 'lrs' step count 0100 is out of range (00-077) in 'lrs 0100'",
                "C source line of a range error");
    expectError("__asmline 3\n\n   ral oas\n__asmline 0\n", "line 4: asm { ... }: a rotate", "blank line counted");
}

// An external symbol OR-combined into an instruction becomes an additive relocation, so an
// addend after it survives the link; OR-combining one into a nonzero address is refused.
void testExternalRelocations() {
    rcc::ObjectFile obj = rcc::assemblePdp7Object("lac ext+5\nlac ext\n");
    require(obj.relocations.size() == 2, "expected 2 relocations, got " + std::to_string(obj.relocations.size()));
    for (const auto &r : obj.relocations) {
        require(r.symbolName == "ext", "relocation against '" + r.symbolName + "'");
        require(r.type == rcc::kPdp7RelocAdd, "OR-combined external relocated with type " + std::to_string(r.type));
    }
    require(obj.textBytes.size() == 6 && obj.textBytes[2] == 5, "lac ext+5 doesn't keep its addend");
    expectError("lac 3 ext\n", "can't be OR-combined into a nonzero address", "OR into a nonzero address",
                rcc::Pdp7OutputFormat::Coff, true);
    expectError("lrs ext\n", "external symbol 'ext' can't be used here", "external step count",
                rcc::Pdp7OutputFormat::Coff, true);
}

// The listing's label table prints every label in full, so labels sharing an 8-character prefix
// stay distinct.
void testListingLabels() {
    std::string list = rcc::assemblePdp7("FN_helper: law 1\nFN_helper_ra: 0\nx: 0\n", rcc::Pdp7OutputFormat::List);
    require(list.find("\nFN_helper 010000 r\n") != std::string::npos, "FN_helper missing from listing:\n" + list);
    require(list.find("\nFN_helper_ra 010001 r\n") != std::string::npos, "FN_helper_ra missing from listing:\n" + list);
    require(list.find("\nx        010002 r\n") != std::string::npos, "short label not padded to 8 columns:\n" + list);
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/pdp7.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        testStepCounts();
        testRelocatableAddresses();
        testErrorLines();
        testExternalRelocations();
        testListingLabels();
        std::cout << "pdp7_assembler_test: " << checked << " encodings and " << rejected
                  << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "pdp7_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
