#include "codegen/pdp1/Pdp1Assembler.h"

#include <cstdio>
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

// The octal words of a `--format=list` listing ("addr: word\tsource" lines), in address order.
std::string listedWords(const std::string &asmText) {
    std::istringstream in(rcc::assemblePdp1(asmText, rcc::Pdp1OutputFormat::List));
    std::string line, words;
    while (std::getline(in, line)) {
        if (line.empty()) break;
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

void expectError(const std::string &asmText, const std::string &needle, const std::string &label) {
    try {
        rcc::assemblePdp1(asmText, rcc::Pdp1OutputFormat::List);
    } catch (const std::runtime_error &e) {
        std::string msg = e.what();
        require(msg.find(needle) != std::string::npos, label + ": error '" + msg + "' doesn't mention '" + needle + "'");
        return;
    }
    throw std::runtime_error(label + ": expected an assembly error, but it assembled");
}

// Every entry of tests/isa/pdp1.txt: `mnemonic | form | variant | real syntax | example... | word(s)`, where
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
    require(checked >= 118, "manifest had only " + std::to_string(checked) + " entries");
    require(rejected >= 49, "manifest had only " + std::to_string(rejected) + " rejected entries");
    return checked;
}

void testShiftCounts() {
    for (int n = 1; n <= 9; n++) {
        char want[8];
        std::snprintf(want, sizeof(want), "%06o", 0671000 | ((1u << n) - 1));
        expectWords("rar " + std::to_string(n) + "\n", want, "rar " + std::to_string(n));
    }
}

void testForwardReferenceAndIndirect() {
    expectWords("jmp i cell\ncell: 0100\n", "610001 000100", "forward indirect");
    expectWords("lac x+1\nx: 5\n6\n", "200002 000005 000006", "address arithmetic");
    expectWords("n = 3\nral n\n", "661007", "equated shift count");
    expectWords("lac 0x10\n", "200020", "hex address");
}

void testErrorLines() {
    expectError("__asmline 12\n   cla\n   jms 5\n__asmline 0\n", "line 13: asm { ... }: unknown instruction 'jms'",
                "C source line of an asm error");
    expectError("__asmline 7\n   ral 12\n__asmline 0\n", "line 7: asm { ... }: 'ral' shift count 12 is out of range in 'ral 12'",
                "C source line of a range error");
}

// The listing's label table prints every label in full, so labels sharing an 8-character prefix
// stay distinct.
void testListingLabels() {
    std::string list = rcc::assemblePdp1("FN_helper: law 1\nFN_helper_ra: 0\nx: 0\n", rcc::Pdp1OutputFormat::List);
    require(list.find("\nFN_helper 000000\n") != std::string::npos, "FN_helper missing from listing:\n" + list);
    require(list.find("\nFN_helper_ra 000001\n") != std::string::npos, "FN_helper_ra missing from listing:\n" + list);
    require(list.find("\nx        000002\n") != std::string::npos, "short label not padded to 8 columns:\n" + list);
}

void testRimTape() {
    std::string tape = rcc::assemblePdp1("law 5\nhlt\n", rcc::Pdp1OutputFormat::Rim);
    // dac 0, 700005, dac 1, 760400, jmp 0: five words, three tape lines each, channel 8 punched.
    require(tape.size() == 15, "RIM tape size " + std::to_string(tape.size()));
    for (char c : tape) require((static_cast<unsigned char>(c) & 0200) != 0, "RIM line without channel 8");
}

}  // namespace

int main(int argc, char **argv) {
    std::string manifest = argc > 1 ? argv[1] : "tests/isa/pdp1.txt";
    try {
        int rejected = 0;
        int checked = testManifest(manifest, rejected);
        testShiftCounts();
        testForwardReferenceAndIndirect();
        testErrorLines();
        testListingLabels();
        testRimTape();
        std::cout << "pdp1_assembler_test: " << checked << " encodings and " << rejected
                  << " rejections from the manifest, plus extra checks, passed\n";
    } catch (const std::exception &e) {
        std::cerr << "pdp1_assembler_test FAILED: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
