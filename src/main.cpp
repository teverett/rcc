// rcc - the retargetable C compiler, for a small C subset.
//
// Reads one or more C source files, parsed separately but merged into one
// program sharing a flat global/function namespace, then compiles the
// result via a Backend (see Codegen.h) and, unless --format=asm, assembles
// it with that target's own in-process assembler.

#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <system_error>
#include <unordered_map>
#include <unordered_set>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#endif

#include "ast/BuildAst.h"
#include "codegen/Codegen.h"
#include "codegen/i386/I386Assembler.h"
#include "frontend/basic/BasicFrontend.h"
#include "frontend/c/CFrontend.h"
#include "frontend/k/KFrontend.h"
#include "frontend/pascal/PascalFrontend.h"
#include "ir/IRBuilder.h"
#include "ir/IRPrinter.h"
#include "ir/IRValidator.h"
#include "optimizers/address_hoisting/AddressHoisting.h"
#include "optimizers/algebraic_simplification/AlgebraicSimplification.h"
#include "optimizers/constant_condition_elimination/ConstantConditionElimination.h"
#include "optimizers/compound_assign_recognition/CompoundAssignRecognition.h"
#include "optimizers/constant_folding/ConstantFolding.h"
#include "optimizers/constant_propagation/ConstantPropagation.h"
#include "optimizers/dead_code_elimination/DeadCodeElimination.h"
#include "optimizers/dead_store_elimination/DeadStoreElimination.h"
#include "optimizers/guard_nonneg/GuardNonNegative.h"
#include "optimizers/identical_code_folding/IdenticalCodeFolding.h"
#include "optimizers/induction_nonneg/InductionNonNegative.h"
#include "optimizers/local_cse/LocalCSE.h"
#include "optimizers/unused_global_elimination/UnusedGlobalElimination.h"
#include "codegen/moarvm/MoarVmCodegen.h"
#include "codegen/parrotvm/ParrotVmCodegen.h"
#include "codegen/pdp1/Pdp1Codegen.h"
#include "codegen/vex/VexCodegen.h"
#include "codegen/pdp7/Pdp7Codegen.h"
#include "codegen/x86_8086/I8086Codegen.h"
#include "codegen/x86_8086/I286Codegen.h"
#include "codegen/m6502/M6502Codegen.h"
#include "codegen/m65c02/M65C02Codegen.h"
#include "codegen/w65816/W65816Codegen.h"
#include "codegen/m68k/M68kCodegen.h"
#include "codegen/tms9900/TMS9900Codegen.h"
#include "codegen/mc68328/MC68328Codegen.h"
#include "codegen/msp430x/Msp430xCodegen.h"
#include "codegen/pdp11/Pdp11Codegen.h"
#include "codegen/z8000/Z8000Codegen.h"
#include "codegen/cp1610/CP1610Codegen.h"
#include "linker/factory/CP1610IntvLinkerFactory.h"
#include "codegen/pdp10/Pdp10Codegen.h"
#include "codegen/i8080/I8080Codegen.h"
#include "codegen/m6809/M6809Codegen.h"
#include "codegen/z80/Z80Codegen.h"
#include "codegen/z180/Z180Codegen.h"
#include "codegen/sm83/SM83Codegen.h"
#include "codegen/i8008/I8008Codegen.h"
#include "codegen/m16c/M16cCodegen.h"
#include "codegen/m32c/M32cCodegen.h"
#include "codegen/r32c/R32cCodegen.h"
#include "codegen/stm8/STM8Codegen.h"
#include "codegen/stm32/STM32Codegen.h"
#include "codegen/i386/I386Codegen.h"
#include "codegen/i486/I486Codegen.h"
#include "codegen/i586/I586Codegen.h"
#include "codegen/pic16/PIC16Codegen.h"
#include "codegen/pic18/PIC18Codegen.h"
#include "codegen/mips/MipsCodegen.h"
#include "codegen/riscv32/Riscv32Codegen.h"
#include "codegen/riscv64/Riscv64Codegen.h"
#include "codegen/armm/ArmMCodegen.h"
#include "codegen/mcs51/MCS51Codegen.h"
#include "codegen/arm/ArmCodegen.h"
#include "codegen/arm64/Arm64Codegen.h"
#include "codegen/arm64/Arm64Assembler.h"
#include "codegen/powerpc/PowerPCCodegen.h"
#include "codegen/sparc/SparcCodegen.h"
#include "codegen/vax/VaxCodegen.h"
#include "codegen/ns32k/NS32kCodegen.h"
#include "codegen/avr/AVRCodegen.h"
#include "codegen/alpha/AlphaCodegen.h"
#include "codegen/saturn/SaturnCodegen.h"
#include "codegen/tms320c6713/Tms320C6713Codegen.h"
#include "codegen/esp8266/Esp8266Codegen.h"
#include "fileformat/FileFormat.h"
#include "linker/Linker.h"
#include "linker/WindowsLinuxLinker.h"
#include "linker/factory/I8086LinkerFactory.h"
#include "linker/factory/Pdp7LinkerFactory.h"
#include "linker/factory/Z80LinkerFactory.h"
#include "linker/factory/Z180LinkerFactory.h"
#include "linker/factory/ColecoLinkerFactory.h"
#include "linker/factory/GameGearLinkerFactory.h"
#include "linker/factory/SmsLinkerFactory.h"
#include "linker/factory/MsxLinkerFactory.h"
#include "linker/factory/SM83LinkerFactory.h"
#include "linker/factory/SordM5LinkerFactory.h"
#include "linker/factory/MtxLinkerFactory.h"
#include "linker/factory/LynxLinkerFactory.h"
#include "linker/factory/Zx81LinkerFactory.h"
#include "linker/factory/M6809LinkerFactory.h"
#include "linker/factory/VectrexLinkerFactory.h"
#include "linker/factory/M6502LinkerFactory.h"
#include "linker/factory/M65C02LinkerFactory.h"
#include "linker/factory/W65816LinkerFactory.h"
#include "linker/factory/I8080LinkerFactory.h"
#include "linker/factory/I8008LinkerFactory.h"
#include "linker/factory/STM8LinkerFactory.h"
#include "linker/factory/MC68328LinkerFactory.h"
#include "linker/factory/Msp430xLinkerFactory.h"
#include "linker/factory/M68kLinkerFactory.h"
#include "linker/factory/Sun2LinkerFactory.h"
#include "linker/factory/AmigaLinkerFactory.h"
#include "linker/factory/Tms9900LinkerFactory.h"
#include "linker/factory/Pdp11LinkerFactory.h"
#include "linker/factory/Z8000LinkerFactory.h"
#include "linker/factory/CP1610LinkerFactory.h"
#include "linker/factory/Pdp10LinkerFactory.h"
#include "linker/factory/M16cLinkerFactory.h"
#include "linker/factory/M32cLinkerFactory.h"
#include "linker/factory/R32cLinkerFactory.h"
#include "linker/factory/I386LinkerFactory.h"
#include "linker/factory/ArmLinkerFactory.h"
#include "linker/factory/ArmMLinkerFactory.h"
#include "linker/factory/Arm64LinkerFactory.h"
#include "linker/factory/STM32LinkerFactory.h"
#include "linker/factory/MipsLinkerFactory.h"
#include "linker/factory/Riscv32LinkerFactory.h"
#include "linker/factory/Riscv64LinkerFactory.h"
#include "linker/factory/PowerPCLinkerFactory.h"
#include "linker/factory/SparcLinkerFactory.h"
#include "linker/factory/VaxLinkerFactory.h"
#include "linker/factory/NS32kLinkerFactory.h"
#include "linker/factory/AVRLinkerFactory.h"
#include "linker/factory/AlphaLinkerFactory.h"
#include "linker/factory/SaturnLinkerFactory.h"
#include "linker/factory/Tms320C6713LinkerFactory.h"
#include "linker/factory/Esp8266LinkerFactory.h"
#include "linker/factory/MCS51LinkerFactory.h"
#include "linker/factory/PIC16LinkerFactory.h"
#include "linker/factory/PIC18LinkerFactory.h"
#include "linker/factory/VexLinkerFactory.h"

namespace {

void usage(const char *argv0) {
    std::cerr << "Usage: " << argv0
              << " [--target=<target>[-<host>]] [--format=asm|<target-specific>] [--out file]\n"
                 "       [-I<dir> ...] [-D<name>[=<value>] ...] [--optimize] [--dump-ir] [--dump-asm] [--verbose]\n"
                 "       file.c|file.bas|file.pas|file.k|file.s [file2.c|file2.bas|file2.pas|file2.k|file2.s ...]\n"
                 "   or: " << argv0
              << " --link [--target=<target>[-<host>]] --format=<target-native> [--gc-sections] [--base=<word-addr>|0x<hex>|$<hex>] [--out file] file1.o [file2.o ...]\n"
                 "\n"
                 "<target> is a backend name (e.g. pdp7, i386, armv8a) and <host> is the real OS\n"
                 "the produced executable runs on - 'none' (the default, meaning freestanding/\n"
                 "bare metal), 'linux', 'windows', or 'macos', wherever that target has one. A\n"
                 "plain --target=<target> is shorthand for '-none'.\n"
                 "\n"
                 "--platform=<name> is sugar for a --target/--format pair under one name (e.g.\n"
                 "--platform=6502-dos33). --list-platforms prints every --target-host combination and\n"
                 "every --platform name this build actually accepts, one per line.\n"
                 "\n"
                 "-I<dir> (repeatable) adds a directory the C frontend's preprocessor searches for\n"
                 "a #include, after a \"...\"-form include's own including-file directory and before\n"
                 "falling back to the as-given/cwd-relative path; ignored by the .bas/.pas/.k frontends.\n"
                 "\n"
                 "-D<name> or -D<name>=<value> (repeatable) predefines a preprocessor macro, as if\n"
                 "'#define <name> <value>' were the first line of every input file - <value> defaults\n"
                 "to '1' when omitted. Applied after every --target's own built-in macro (__PDP7__ and\n"
                 "so on), so -D can override one of those too.\n"
                 "\n"
                 "A .s source file is assembled as-is: already-generated target assembly text in\n"
                 "rcc's own grammar (docs/asm.md, the same text --dump-asm saves and an `asm { }`\n"
                 "block's own syntax), handed straight to the selected --target's in-process\n"
                 "assembler with no preprocessing, frontend, or codegen pass.\n"
                 "\n"
                 "A non-coff --format takes exactly one source file (.c, .bas, .pas, .k, or .s) - real separate\n"
                 "compilation is now the only way to combine more than one: compile each file on its own\n"
                 "with --format=coff (one invocation, several files, each compiled completely\n"
                 "independently - one build/<name>.o per file), then combine every .o with\n"
                 "--link into the final program. Hosted ELF/i386, PE/i386 and Mach-O/arm64\n"
                 "executables are linked internally. Standard object archives are selected lazily;\n"
                 "the built-in hosted C runtime provides puts; i386 ELF shared libraries and\n"
                 "function-only COFF import libraries are supported. External linker options,\n"
                 "linker scripts, and unsupported imports are rejected explicitly.\n";
}

// Strips directory and a known source extension (e.g. "src/s5.c" -> "s5",
// "src/prog.bas" -> "prog") for naming --dump-ir/--dump-asm output files.
std::string baseName(const std::string &srcPath) {
    size_t slash = srcPath.find_last_of('/');
    std::string base = (slash == std::string::npos) ? srcPath : srcPath.substr(slash + 1);
    for (const std::string &ext :
         {std::string(".c"), std::string(".bas"), std::string(".pas"), std::string(".k"), std::string(".s")}) {
        if (base.size() > ext.size() && base.substr(base.size() - ext.size()) == ext) {
            return base.substr(0, base.size() - ext.size());
        }
    }
    return base;
}

// Which Frontend (source file -> rcc::AST.h's Program - see
// frontend/Frontend.h) a source file's own extension selects. Each file
// in one compile picks its own frontend independently - see
// compileOneFile's own call to this - though mixing languages in one
// program is of limited use today since every frontend that can
// synthesize its own `main` (BasicFrontend and PascalFrontend, so far)
// will collide with another file's `main`, same as two C files each
// defining `main` already do.
std::unique_ptr<rcc::Frontend> makeFrontend(const std::string &srcPath) {
    if (srcPath.size() > 4 && srcPath.substr(srcPath.size() - 4) == ".bas") {
        return std::make_unique<rcc::BasicFrontend>();
    }
    if (srcPath.size() > 4 && srcPath.substr(srcPath.size() - 4) == ".pas") {
        return std::make_unique<rcc::PascalFrontend>();
    }
    if (srcPath.size() > 2 && srcPath.substr(srcPath.size() - 2) == ".k") {
        return std::make_unique<rcc::KFrontend>();
    }
    if (srcPath.size() > 2 && srcPath.substr(srcPath.size() - 2) == ".c") {
        return std::make_unique<rcc::CFrontend>();
    }
    throw std::runtime_error(srcPath + ": unrecognized source file extension (expected .c, .bas, .pas, or .k)");
}

// MinGW's mkdir() (no <sys/stat.h>) takes no mode argument, so every
// caller goes through this rather than calling mkdir() directly.
void makeDir(const std::string &path) {
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0755);
#endif
}

void writeToBuildDir(const std::string &name, const std::string &content, bool binary = false) {
    makeDir("build");  // any failure here surfaces via the ofstream below instead
    std::ofstream out("build/" + name, binary ? std::ios::binary : std::ios::out);
    if (!out) {
        std::cerr << "warning: could not write build/" << name << "\n";
        return;
    }
    out << content;
}

// Writes `dbg` (if present - a backend with no debugMapPreLink() override, or an object format
// it doesn't recognize, yields nullopt) as `<objPath>.dbgpre`, the pre-link --debug-map sidecar
// a later --link reads back (see Linker.h's own comment on how it's consumed). `objPath` is
// wherever the matching .o actually landed - build/<name>.o when --out was omitted, --out's own
// path otherwise - so the sidecar is always found by simply appending ".dbgpre" to the .o path.
void writeDebugMapPreLink(const std::string &objPath, const std::optional<std::string> &dbg) {
    if (!dbg) return;
    std::ofstream out(objPath + ".dbgpre");
    if (!out) {
        std::cerr << "warning: could not write " << objPath << ".dbgpre\n";
        return;
    }
    out << *dbg;
}

// Reads `<objPath>.dbgpre` (if it exists - the common case, a runtime library compiled without
// --debug-map, simply has none) and fills `obj`'s own debug fields from it, in the exact
// FILE/SYM/LINE shape writeDebugMapPreLink() wrote. `obj.debugLines`' own `fileId` is left at its
// default (1, meaningless pre-link - see ObjectFile.h's own comment); TargetLinker::merge()
// assigns the real one once every input is combined.
void readDebugMapPreLink(const std::string &objPath, rcc::ObjectFile &obj) {
    std::ifstream in(objPath + ".dbgpre");
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ls(line);
        std::string tag;
        ls >> tag;
        if (tag == "FILE") {
            int fileId;
            std::string path;
            ls >> fileId >> path;
            obj.debugSourceFile = path;
        } else if (tag == "SYM") {
            uint32_t addr;
            std::string name, kind;
            ls >> addr >> name >> kind;
            obj.debugSymbolNames.push_back({name, kind == "FUNC"});
        } else if (tag == "LINE") {
            uint32_t addr, fileId, lineNo;
            ls >> addr >> fileId >> lineNo;
            obj.debugLines.push_back({addr, lineNo});
        }
    }
}

// Formats `linked`'s own debugFiles/debugLines/debugSymbolNames (already combined and address-
// shifted by TargetLinker::merge()) into the same plain-text FILE/SYM/LINE shape every whole-
// program --debug-map produces - see docs/debug-map.md. A SYM/LINE whose own symbol got dropped
// by `--gc-sections` is simply left out, same as it never having been compiled at all.
std::string formatLinkedDebugMap(const rcc::ObjectFile &linked) {
    std::unordered_map<std::string, const rcc::ObjSymbol *> byName;
    for (const rcc::ObjSymbol &s : linked.symbols) byName[s.name] = &s;

    struct SymRow {
        uint32_t addr;
        std::string name;
        bool isFunc;
    };
    std::vector<SymRow> symRows;
    for (const auto &nameIsFunc : linked.debugSymbolNames) {
        // The sidecar's own SYM line already carries the bare name (each backend's
        // writeDebugMap() strips the "fn_"/"g_" - or uppercase "FN_"/"G_" - prefix before
        // printing it, same as a whole-program --debug-map does), but `linked.symbols` still
        // carries the real, prefixed assembler label (needed for cross-object linking) - so the
        // bare name is tried first, then every known prefix convention, before giving up.
        const rcc::ObjSymbol *sym = nullptr;
        for (const std::string &candidate : {nameIsFunc.first, (nameIsFunc.second ? "fn_" : "g_") + nameIsFunc.first,
                                               (nameIsFunc.second ? "FN_" : "G_") + nameIsFunc.first}) {
            auto it = byName.find(candidate);
            if (it != byName.end()) {
                sym = it->second;
                break;
            }
        }
        if (!sym) continue;
        uint32_t addr = sym->isData ? sym->value : linked.base + sym->value;
        symRows.push_back({addr, nameIsFunc.first, nameIsFunc.second});
    }
    std::sort(symRows.begin(), symRows.end(), [](const SymRow &a, const SymRow &b) { return a.addr < b.addr; });

    std::vector<rcc::ObjDebugLine> lineRows = linked.debugLines;
    std::sort(lineRows.begin(), lineRows.end(),
              [](const rcc::ObjDebugLine &a, const rcc::ObjDebugLine &b) { return a.offset < b.offset; });

    std::ostringstream out;
    for (size_t i = 0; i < linked.debugFiles.size(); i++) out << "FILE " << (i + 1) << " " << linked.debugFiles[i] << "\n";
    for (const SymRow &r : symRows) out << "SYM " << r.addr << " " << r.name << " " << (r.isFunc ? "FUNC" : "DATA") << "\n";
    for (const rcc::ObjDebugLine &l : lineRows) out << "LINE " << (linked.base + l.offset) << " " << l.fileId << " " << l.line << "\n";
    return out.str();
}

// Every name makeBackend()/makeLinker() accept as --target (aliases sharing
// a backend, like 8088->8086, are listed separately since each is
// independently valid on the command line). Used both for "unknown
// --target" error messages and for --list-platforms.
const std::vector<std::string> kTargetNames = {
    "pdp1", "pdp7", "8086", "8088", "8086-dos", "i286", "i286-dos", "6502", "65c02", "atari2600", "2a03", "5200", "68000", "68010", "68010-sun2", "68000-amiga", "mc68328", "msp430x", "pdp11", "pdp10", "8080", "z80", "z80-coleco", "z80-gamegear", "z80-sms", "z80-msx", "z80-msx2", "z80-kaypro", "z80-sordm5", "z80-mtx", "z80-lynx", "z80-einstein", "z80-zx81", "z180", "6809", "6809-vectrex", "8008",
    "stm8", "stm32", "i386", "i386-pcbios", "i486", "i586", "m16c", "m30626fjpfp", "m32c", "r32c", "pic16", "pic18", "r10000", "r4000", "cortex-m3",
    "cortex-m4", "cortex-m7", "cortex-m33", "8051", "8052", "8031", "8032", "armv7a", "armv8a", "powerpc", "sparc",
    "vax-KA780", "vax750", "vax730", "vax725", "vax782", "vax784", "vax785",
    "vax8600", "vax8650", "vax8200", "vax8250", "vax8300", "vax8350",
    "vax8800", "vax8820", "vax8830", "vax8840",
    "microvax1", "microvax2", "microvax3300", "microvax3400", "microvax3500",
    "microvax3600", "microvax3800", "microvax3900",
    "vaxstation2000", "vaxstation3100", "vaxstation4000",
    "vax4000", "vax6000", "vax7000", "vax9000",
    "rtvax300",
    "ns32k",
    "avr", "alpha", "saturn", "tms320c6713", "tms9900", "z8000", "cp1610", "cp1610-intv", "parrotvm", "vex", "moarvm",
    "riscv32", "riscv64", "sm83-gameboy", "w65816", "esp8266",
};

std::string knownTargetsList() {
    std::string result;
    for (size_t i = 0; i < kTargetNames.size(); ++i) result += (i ? ", " : "") + kTargetNames[i];
    return result;
}

// The host component of a <target>-<host> triple: which real OS (if any) a
// target's backend can produce a hosted executable for, via
// linker/WindowsLinuxLinker.h (i386) or linker/MacOSLinker.h (armv8a).
// "none" (freestanding/bare metal) is the only host every target supports.
std::vector<std::string> hostsFor(const std::string &target) {
    if (target == "i386") return {"none", "linux", "windows"};
    if (target == "armv8a") return {"none", "macos"};
    return {"none"};
}

// Parses a --target value shaped like a GNU-style <target>-<host> triple:
// rcc's own backend name is already the "target" component (the ISA rcc
// generates code for); "host" here is the real OS the produced executable
// will run on. A target name containing its own dash (e.g. cortex-m3) is
// unaffected, since the suffix after the last dash is only treated as a
// host when it actually names one.
struct ParsedTarget {
    std::string target;
    std::string host = "none";
};
ParsedTarget parseTargetTriple(const std::string &value) {
    static const std::vector<std::string> hostNames = {"none", "linux", "windows", "macos"};
    size_t dash = value.find_last_of('-');
    if (dash != std::string::npos) {
        std::string suffix = value.substr(dash + 1);
        if (std::find(hostNames.begin(), hostNames.end(), suffix) != hostNames.end()) {
            return {value.substr(0, dash), suffix};
        }
    }
    return {value, "none"};
}

// Several --target names below are deliberate, software-identical aliases
// for another target rather than distinct backends (8088->8086, r4000->
// r10000, cortex-m4/m7->cortex-m3, 8031/8032/8051/8052 all share one
// backend, every VAX model name below->vax-KA780): each pair's real hardware
// differences are invisible to any instruction this compiler emits, so
// there's nothing for a separate Codegen to do differently.
//
// Every VAX implementation DEC ever shipped - the TTL/ECL VAX-11s, the ECL
// 8000-series, the single-chip CMOS MicroVAX/VAXstation line, the later
// NVAX/CVAX-based 4000/6000/7000/9000 series, and the embedded rtVAX -
// shares one instruction set and calling convention, so they all share
// VaxCodegen/makeVaxLinker; see kVaxTargets' own per-name predefined macro
// below for the only thing that tells them apart in source.
bool isVaxTarget(const std::string &target) {
    static const std::unordered_set<std::string> kVaxTargets = {
        "vax-KA780", "vax750", "vax730", "vax725", "vax782", "vax784", "vax785",
        "vax8600", "vax8650", "vax8200", "vax8250", "vax8300", "vax8350",
        "vax8800", "vax8820", "vax8830", "vax8840",
        "microvax1", "microvax2", "microvax3300", "microvax3400", "microvax3500",
        "microvax3600", "microvax3800", "microvax3900",
        "vaxstation2000", "vaxstation3100", "vaxstation4000",
        "vax4000", "vax6000", "vax7000", "vax9000",
        "rtvax300",
    };
    return kVaxTargets.count(target) != 0;
}

std::unique_ptr<rcc::Backend> makeBackend(const std::string &target) {
    if (target == "parrotvm") return std::make_unique<rcc::ParrotVmCodegen>();
    if (target == "moarvm") return std::make_unique<rcc::MoarVmCodegen>();
    if (target == "vex") return std::make_unique<rcc::VexCodegen>();
    if (target == "pdp1") return std::make_unique<rcc::Pdp1Codegen>();
    if (target == "pdp7") return std::make_unique<rcc::Pdp7Codegen>();
    if (target == "8086" || target == "8088") return std::make_unique<rcc::I8086Codegen>();
    if (target == "8086-dos") return std::make_unique<rcc::I8086Codegen>(/*dosAbi=*/true);
    if (target == "i286") return std::make_unique<rcc::I286Codegen>();
    if (target == "i286-dos") return std::make_unique<rcc::I286Codegen>(/*dosAbi=*/true);
    if (target == "6502") return std::make_unique<rcc::M6502Codegen>();
    if (target == "atari2600") return std::make_unique<rcc::M6502Codegen>(rcc::M6502Codegen::Variant::Atari2600);
    if (target == "2a03") return std::make_unique<rcc::M6502Codegen>(rcc::M6502Codegen::Variant::Nes2A03);
    if (target == "5200") return std::make_unique<rcc::M6502Codegen>(rcc::M6502Codegen::Variant::Atari5200);
    if (target == "65c02") return std::make_unique<rcc::M65C02Codegen>();
    if (target == "w65816") return std::make_unique<rcc::W65816Codegen>();
    if (target == "68000") return std::make_unique<rcc::M68kCodegen>();
    if (target == "68010") return std::make_unique<rcc::M68kCodegen>(rcc::M68kCpu::M68010);
    if (target == "68010-sun2") {
        return std::make_unique<rcc::M68kCodegen>(rcc::M68kCpu::M68010, rcc::M68kCodegen::Platform::Sun2);
    }
    if (target == "68000-amiga") {
        return std::make_unique<rcc::M68kCodegen>(rcc::M68kCpu::M68000, rcc::M68kCodegen::Platform::Amiga);
    }
    if (target == "tms9900") return std::make_unique<rcc::TMS9900Codegen>();
    if (target == "mc68328") return std::make_unique<rcc::MC68328Codegen>();
    if (target == "msp430x") return std::make_unique<rcc::Msp430xCodegen>();
    if (target == "pdp11") return std::make_unique<rcc::Pdp11Codegen>();
    if (target == "pdp10") return std::make_unique<rcc::Pdp10Codegen>();
    if (target == "8080") return std::make_unique<rcc::I8080Codegen>();
    if (target == "z80-coleco") return std::make_unique<rcc::Z80Codegen>(rcc::Z80Codegen::Variant::Coleco);
    if (target == "z80-gamegear") return std::make_unique<rcc::Z80Codegen>(rcc::Z80Codegen::Variant::GameGear);
    if (target == "z80-sms") return std::make_unique<rcc::Z80Codegen>(rcc::Z80Codegen::Variant::Sms);
    if (target == "z80-msx") return std::make_unique<rcc::Z80Codegen>(rcc::Z80Codegen::Variant::Msx);
    if (target == "z80" || target == "z80-msx2" ||
        target == "z80-kaypro" || target == "z80-sordm5" || target == "z80-mtx" || target == "z80-lynx" ||
        target == "z80-einstein" ||
        target == "z80-zx81")
        return std::make_unique<rcc::Z80Codegen>();
    if (target == "z180") return std::make_unique<rcc::Z180Codegen>();
    if (target == "sm83-gameboy") return std::make_unique<rcc::SM83Codegen>();
    if (target == "6809") return std::make_unique<rcc::M6809Codegen>();
    if (target == "6809-vectrex") return std::make_unique<rcc::M6809Codegen>(/*vectrex=*/true);
    if (target == "8008") return std::make_unique<rcc::I8008Codegen>();
    if (target == "stm8") return std::make_unique<rcc::STM8Codegen>();
    if (target == "stm32") return std::make_unique<rcc::STM32Codegen>();
    if (target == "i386") return std::make_unique<rcc::I386Codegen>();
    if (target == "i386-pcbios") return std::make_unique<rcc::I386Codegen>();
    if (target == "i486") return std::make_unique<rcc::I486Codegen>();
    if (target == "i586") return std::make_unique<rcc::I586Codegen>();
    if (target == "m16c" || target == "m30626fjpfp") return std::make_unique<rcc::M16cCodegen>();
    if (target == "m32c") return std::make_unique<rcc::M32cCodegen>();
    if (target == "r32c") return std::make_unique<rcc::R32cCodegen>();
    if (target == "pic16") return std::make_unique<rcc::PIC16Codegen>();
    if (target == "pic18") return std::make_unique<rcc::PIC18Codegen>();
    if (target == "r10000" || target == "r4000") return std::make_unique<rcc::MipsCodegen>();
    if (target == "riscv32") return std::make_unique<rcc::Riscv32Codegen>();
    if (target == "riscv64") return std::make_unique<rcc::Riscv64Codegen>();
    if (target == "cortex-m3" || target == "cortex-m4" || target == "cortex-m7" || target == "cortex-m33") {
        return std::make_unique<rcc::ArmMCodegen>(/*isM33=*/target == "cortex-m33");
    }
    if (target == "8051" || target == "8052" || target == "8031" || target == "8032") {
        return std::make_unique<rcc::MCS51Codegen>();
    }
    // armv7a (32-bit AArch32) and armv8a (64-bit AArch64) are genuinely
    // different instruction sets, each with its own Codegen.
    if (target == "armv7a") return std::make_unique<rcc::ArmCodegen>();
    if (target == "armv8a") return std::make_unique<rcc::Arm64Codegen>();
    if (target == "powerpc") return std::make_unique<rcc::PowerPCCodegen>();
    if (target == "sparc") return std::make_unique<rcc::SparcCodegen>();
    if (isVaxTarget(target)) return std::make_unique<rcc::VaxCodegen>();
    if (target == "ns32k") return std::make_unique<rcc::NS32kCodegen>();
    if (target == "avr") return std::make_unique<rcc::AVRCodegen>();
    if (target == "alpha") return std::make_unique<rcc::AlphaCodegen>();
    if (target == "saturn") return std::make_unique<rcc::SaturnCodegen>();
    if (target == "tms320c6713") return std::make_unique<rcc::Tms320C6713Codegen>();
    if (target == "esp8266") return std::make_unique<rcc::Esp8266Codegen>();
    if (target == "z8000") return std::make_unique<rcc::Z8000Codegen>();
    if (target == "cp1610" || target == "cp1610-intv") return std::make_unique<rcc::CP1610Codegen>();
    return nullptr;
}

std::unique_ptr<rcc::TargetLinker> makeLinker(const std::string &target,
                                               std::optional<uint32_t> baseAddressWords = std::nullopt) {
    if (target == "pdp7") {
        return baseAddressWords ? rcc::makePdp7Linker(*baseAddressWords) : rcc::makePdp7Linker();
    }
    if (target == "8086" || target == "8088") return rcc::makeI8086Linker();
    if (target == "8086-dos") return rcc::makeI8086DosLinker();
    // i286/i286-dos reuse the plain 8086/8086-dos linkers unchanged: the 80286 entry/exit
    // sequence and base address are identical to 8086's own (I8086Codegen::generate() only
    // ever branches on dosAbi_, never on which assembler variant the caller picked), so
    // there's nothing a dedicated i286 linker would do differently.
    if (target == "i286") return rcc::makeI8086Linker();
    if (target == "i286-dos") return rcc::makeI8086DosLinker();
    if (target == "z80") return baseAddressWords ? rcc::makeZ80Linker(*baseAddressWords) : rcc::makeZ80Linker();
    if (target == "z80-coleco") return rcc::makeColecoLinker();
    if (target == "z80-gamegear") return rcc::makeGameGearLinker();
    if (target == "z80-sms") return rcc::makeSmsLinker();
    if (target == "z80-msx") return rcc::makeMsxLinker();
    if (target == "z80-msx2") return rcc::makeMsx2Linker();
    if (target == "z80-kaypro") return rcc::makeZ80KayproLinker();
    if (target == "z80-sordm5") return rcc::makeSordM5Linker();
    if (target == "z80-mtx") return rcc::makeMtxLinker();
    if (target == "z80-lynx") return rcc::makeLynxLinker();
    if (target == "z80-einstein") return rcc::makeZ80EinsteinLinker();
    if (target == "z80-zx81") return baseAddressWords ? rcc::makeZx81Linker(*baseAddressWords) : rcc::makeZx81Linker();
    if (target == "z180") return baseAddressWords ? rcc::makeZ180Linker(*baseAddressWords) : rcc::makeZ180Linker();
    if (target == "sm83-gameboy") return rcc::makeGameboyLinker();
    if (target == "6809") return rcc::makeM6809Linker();
    if (target == "6809-vectrex") return rcc::makeVectrexLinker();
    if (target == "6502") {
        return baseAddressWords ? rcc::makeM6502Linker(*baseAddressWords) : rcc::makeM6502Linker();
    }
    if (target == "atari2600") {
        return baseAddressWords ? rcc::makeAtari2600Linker(*baseAddressWords) : rcc::makeAtari2600Linker();
    }
    if (target == "2a03") {
        return baseAddressWords ? rcc::makeNes2A03Linker(*baseAddressWords) : rcc::makeNes2A03Linker();
    }
    if (target == "5200") {
        return baseAddressWords ? rcc::makeAtari5200Linker(*baseAddressWords) : rcc::makeAtari5200Linker();
    }
    if (target == "65c02") {
        return baseAddressWords ? rcc::makeM65C02Linker(*baseAddressWords) : rcc::makeM65C02Linker();
    }
    if (target == "w65816") return rcc::makeW65816Linker();
    if (target == "8080") return rcc::makeI8080Linker();
    if (target == "8008") return rcc::makeI8008Linker();
    if (target == "stm8") return rcc::makeSTM8Linker();
    if (target == "mc68328") return rcc::makeMC68328Linker();
    if (target == "msp430x") return rcc::makeMsp430xLinker();
    if (target == "68000" || target == "68010") return rcc::makeM68kLinker();
    if (target == "68010-sun2") return rcc::makeSun2Linker();
    if (target == "68000-amiga") return rcc::makeAmigaLinker();
    if (target == "tms9900") return rcc::makeTMS9900Linker();
    if (target == "pdp11") return rcc::makePdp11Linker();
    if (target == "z8000") return rcc::makeZ8000Linker();
    if (target == "cp1610") return rcc::makeCP1610Linker();
    if (target == "cp1610-intv") return rcc::makeCP1610IntvLinker();
    if (target == "pdp10") return rcc::makePdp10Linker();
    if (target == "m16c" || target == "m30626fjpfp") return rcc::makeM16cLinker();
    if (target == "m32c") return rcc::makeM32cLinker();
    if (target == "r32c") return rcc::makeR32cLinker();
    if (target == "i386" || target == "i486" || target == "i586") return rcc::makeI386Linker();
    if (target == "i386-pcbios") {
        return baseAddressWords ? rcc::makeI386PcBiosLinker(*baseAddressWords) : rcc::makeI386PcBiosLinker();
    }
    if (target == "armv7a") return rcc::makeArmLinker();
    if (target == "armv8a") return rcc::makeArm64Linker();
    if (target == "cortex-m3" || target == "cortex-m4" || target == "cortex-m7") return rcc::makeArmMLinker();
    if (target == "cortex-m33") {
        return baseAddressWords ? rcc::makeArmMLinker(/*includeUf2=*/true, *baseAddressWords)
                                 : rcc::makeArmMLinker(/*includeUf2=*/true);
    }
    if (target == "stm32") return rcc::makeSTM32Linker();
    if (target == "r10000" || target == "r4000") return rcc::makeMipsLinker();
    if (target == "riscv32") return rcc::makeRiscv32Linker();
    if (target == "riscv64") return rcc::makeRiscv64Linker();
    if (target == "powerpc") return rcc::makePowerPCLinker();
    if (target == "sparc") return rcc::makeSparcLinker();
    if (isVaxTarget(target)) return rcc::makeVaxLinker();
    if (target == "ns32k") return rcc::makeNS32kLinker();
    if (target == "avr") return rcc::makeAVRLinker();
    if (target == "alpha") return rcc::makeAlphaLinker();
    if (target == "saturn") return rcc::makeSaturnLinker();
    if (target == "tms320c6713") return rcc::makeTms320C6713Linker();
    if (target == "esp8266") return rcc::makeEsp8266Linker();
    if (target == "8051" || target == "8052" || target == "8031" || target == "8032") return rcc::makeMCS51Linker();
    if (target == "pic16") return rcc::makePIC16Linker();
    if (target == "pic18") return rcc::makePIC18Linker();
    if (target == "vex") return rcc::makeVexLinker();
    return nullptr;
}

// Every human-facing "<target>-<format>" platform name this project
// supports, e.g. "6502-dos33" or "z80-coleco-colecorom", built by
// enumerating kTargetNames x each target's own valid output formats -
// never by splitting a name string back apart, so a target name that
// itself contains a dash (z80-coleco, 8086-dos, cortex-m3) is never
// ambiguous. A target with a real TargetLinker uses its
// outputFormats() (the --link-stage formats); `pdp1` (no TargetLinker/
// --link step at all) and `tms320c6713` (outputFormats() is empty -
// asm-only) fall back to their own Backend::assembledFormats() instead,
// so every target still appears here even with no --link support - "asm"
// is dropped from that fallback since it's "print the assembly text",
// not a file-produced convention, consistent with how outputFormats()
// never lists it either. The three hosted triples (i386-linux/windows,
// armv8a-macos) already fully name their own single, implied format
// (see the `derivedFormat` logic below) and need no format suffix, so
// they're listed as plain target-host pairs with an empty `format` -
// --platform= resolution leaves `format` unset for these and lets that
// existing derivation run normally.
struct Platform {
    std::string name;
    std::string target;
    std::string format;  // empty for a hosted triple, whose format is implied, not chosen.
};
std::vector<Platform> allPlatforms() {
    std::vector<Platform> platforms;
    for (const auto &name : kTargetNames) {
        std::vector<std::string> formats;
        std::unique_ptr<rcc::TargetLinker> linker = makeLinker(name);
        if (linker) formats = linker->outputFormats();
        // tms320c6713's own linker exists but has an empty outputFormats()
        // (asm-only, no relocatable object format at all - see that
        // target's own LinkerFactory header comment); pdp1 has no
        // TargetLinker/--link step at all. Either way, fall back to the
        // target's own single-file-compile Backend::assembledFormats() so
        // every target still appears in this table.
        if (formats.empty()) {
            std::unique_ptr<rcc::Backend> backend = makeBackend(name);
            for (const auto &f : backend->assembledFormats()) {
                if (f != "asm") formats.push_back(f);
            }
        }
        for (const auto &format : formats) platforms.push_back({name + "-" + format, name, format});
    }
    for (const auto &target : {std::string("i386"), std::string("armv8a")}) {
        for (const auto &host : hostsFor(target)) {
            if (host != "none") platforms.push_back({target + "-" + host, target + "-" + host, ""});
        }
    }
    std::sort(platforms.begin(), platforms.end(), [](const Platform &a, const Platform &b) { return a.name < b.name; });
    return platforms;
}

// The chip/machine Backend::description() is queried from: `platform.target` for most
// platforms, but the three hosted triples (i386-linux/windows, armv8a-macos) carry the
// host folded into `target` itself ("i386-linux") - makeBackend() only knows the bare
// target name, so that suffix is stripped back off here.
std::string backendTargetOf(const Platform &platform) {
    // Matched by the exact triple string, not a "starts with i386-"/"armv8a-" prefix check:
    // a prefix check would also wrongly swallow a non-hosted target that merely happens to
    // start with "i386-" (e.g. "i386-pcbios"), so this names hostsFor()'s own three real
    // hosted triples exhaustively instead.
    for (const std::string &hostedTriple : {std::string("i386-linux"), std::string("i386-windows"),
                                             std::string("armv8a-macos")}) {
        if (platform.target == hostedTriple) {
            return hostedTriple.substr(0, hostedTriple.find('-'));
        }
    }
    return platform.target;
}

// Short, human-readable description of a `--format` value, for --list-platforms. Covers every
// name fileFormatKindFromName() accepts, plus the non-FileFormatKind single-file-compile-only
// names (`asm`, `objraw`, `hex`) that never reach that function.
std::string formatDescription(const std::string &format) {
    static const std::map<std::string, std::string> kDescriptions = {
        {"asm", "generated assembly text, not assembled"},
        {"raw", "flat binary image, no container"},
        {"objraw", "bare assembled bytes, symbol-less, inspection only"},
        {"hex", "Intel HEX records"},
        {"coff", "COFF relocatable object"},
        {"elf", "ELF relocatable object"},
        {"macho", "Mach-O relocatable object"},
        {"aout", "a.out relocatable object"},
        {"a7out", "PDP-7 word-oriented paper-tape object"},
        {"list", "human-readable debug listing"},
        {"ptr", "PDP-7 paper-tape reader format"},
        {"rim", "bootable paper tape (own loader protocol)"},
        {"dos33", "Apple DOS 3.3 \"B\" binary file"},
        {"prodos", "ProDOS binary file with directory metadata footer"},
        {"cmd", "TRS-80 DOS \"/CMD\" load-module byte stream"},
        {"colecorom", "ColecoVision cartridge ROM image"},
        {"decb", "CoCo Disk Extended Color BASIC LOADM/CLOADM byte stream"},
        {"prg", "Commodore PRG byte stream (load address plus bytes)"},
        {"atari", "Atari 400/800 DOS binary-load byte stream"},
        {"a26", "Atari 2600 cartridge ROM image"},
        {"nes", "iNES ROM image"},
        {"a5200", "Atari 5200 cartridge ROM image"},
        {"intvbin", "Mattel Intellivision cartridge ROM image (plain .bin, $5000-based)"},
        {"sna", "ZX Spectrum 48K .sna snapshot"},
        {"amsdos", "Amstrad CPC file header plus data"},
        {"vectrex", "GCE Vectrex cartridge ROM image"},
        {"ssd", "Acorn DFS single-sided disc image"},
        {"a2boot", "self-booting Apple ][ disk image (no DOS 3.3/ProDOS filesystem; see src/bootloader/apple2)"},
        {"msxrom", "MSX cartridge ROM image"},
        {"sms", "Sega Master System cartridge ROM image"},
        {"gg", "Sega Game Gear cartridge ROM image"},
        {"ace", "Jupiter Ace cassette \"bytes file\" (header plus data chunk)"},
        {"uf2", "UF2 (USB Flashing Format) - Raspberry Pi RP2350 BOOTSEL drive image"},
        {"gbrom", "Game Boy cartridge ROM image"},
        {"snesrom", "Super Nintendo/Super Famicom LoROM cartridge ROM image"},
        {"img", "bootable PC BIOS floppy disk image (no DOS/filesystem; see src/bootloader/i386pcbios)"},
        {"trs80m1boot", "bootable TRS-80 Model I floppy disk image (no TRSDOS; see src/bootloader/trs80)"},
        {"trs80m3boot", "bootable TRS-80 Model III floppy disk image (no TRSDOS; see src/bootloader/trs80)"},
        {"esp8266img", "esptool.py ESP8266 firmware image (magic/segment/checksum, single IRAM segment)"},
    };
    auto it = kDescriptions.find(format);
    return it != kDescriptions.end() ? it->second : "";
}

void listPlatforms() {
    for (const auto &platform : allPlatforms()) {
        std::unique_ptr<rcc::Backend> backend = makeBackend(backendTargetOf(platform));
        std::cout << platform.name;
        if (backend) std::cout << "    " << backend->description();
        if (!platform.format.empty()) {
            std::string fmtDesc = formatDescription(platform.format);
            if (!fmtDesc.empty()) std::cout << " - " << fmtDesc;
        }
        std::cout << "\n";
    }
}

// Compiles exactly one source file with no visibility into any other file
// on this invocation. `allowExternal` (true only for --format=coff) is
// threaded through to both buildIR() and Backend::generate()'s objectMode.
// A `.s` input skips the frontend/IR/codegen pipeline entirely: its text is
// already target assembly in rcc's own grammar (docs/asm.md), read as-is and
// handed to assembleOne() exactly like generate()'s own output below.
//
// `dumpAsmTextOut`, when non-null, receives the text --dump-asm would write
// instead of this function writing it itself - the single-file call site
// uses this to defer the actual write until after it's checked `--out`
// doesn't collide with it, so a refused compile (collision) never leaves
// that file on disk half-written by this function first. The multi-file
// (`--format=coff`, several inputs) call site passes nullptr: `--out` is
// never given alongside several inputs (checked earlier), so there's no
// collision to defer for and the old immediate-write behavior is fine.
std::string compileOneFile(const std::string &srcPath, const std::map<std::string, std::string> &predefinedMacros,
                             const std::vector<std::string> &includePaths, rcc::Backend &backend, bool allowExternal,
                             bool optimize, bool dumpIr, bool dumpAsm, bool verbose,
                             std::optional<std::string> *dumpAsmTextOut = nullptr) {
    if (srcPath.size() > 2 && srcPath.substr(srcPath.size() - 2) == ".s") {
        std::ifstream in(srcPath);
        if (!in) throw std::runtime_error(srcPath + ": could not open file");
        std::ostringstream ss;
        ss << in.rdbuf();
        std::string asmText = ss.str();
        if (dumpIr) {
            throw std::runtime_error(srcPath + ": --dump-ir has nothing to dump for an already-assembled .s input");
        }
        if (dumpAsm) {
            if (dumpAsmTextOut) {
                *dumpAsmTextOut = asmText;
            } else {
                writeToBuildDir(baseName(srcPath) + backend.sourceExtension(), asmText);
            }
        }
        return asmText;
    }

    rcc::Program prog;
    std::unique_ptr<rcc::Frontend> frontend = makeFrontend(srcPath);
    rcc::setAsmGrammarCheck(!backend.parsesOwnAsmSyntax());
    frontend->parseAndMergeFile(srcPath, predefinedMacros, includePaths, prog);

    rcc::ir::Program irProg = rcc::buildIR(prog, backend.typeWidths(), allowExternal, verbose);

    if (optimize) {
        // Constant propagation first: substituting a Var read with its
        // known literal value both feeds ConstantFolding new
        // literal-literal expressions to fold and, once a local's only
        // reads are gone, feeds DeadCodeElimination a now-unused
        // declaration to drop.
        rcc::ConstantPropagation cprop;
        cprop.run(irProg, srcPath, verbose);
        // Constant folding next, so DeadCodeElimination can reason about
        // initializers it collapses to a side-effect-free constant.
        rcc::ConstantFolding cf;
        cf.run(irProg, srcPath, verbose);
        // After ConstantFolding so an `if`/`while` condition it just
        // reduced to an IntLit is caught here too; before every pass below
        // so they never waste work optimizing a branch this one deletes.
        rcc::ConstantConditionElimination cce;
        cce.run(irProg, srcPath, verbose);
        // Strength reduction only rewrites an op whose other operand isn't
        // a literal, so ordering after constant folding loses nothing.
        rcc::AlgebraicSimplification algsimp;
        algsimp.run(irProg, srcPath, verbose);
        // After AlgebraicSimplification, before LocalCSE, for the same
        // canonicalization reason: a hand-desugared `t = t <op> e` this
        // pass folds into `t <op>= e` should look that way to every pass
        // below, not like two independent reads of `t`.
        rcc::CompoundAssignRecognition car;
        car.run(irProg, srcPath, verbose);
        // Local CSE after the above so it matches each pass's canonicalized
        // form (e.g. a strength-reduced `x << 1`, not the original `x * 2`).
        rcc::LocalCSE cse;
        cse.run(irProg, srcPath, verbose);
        // After LocalCSE for the same canonicalization reason. Needs
        // backend.typeWidths() (to scale a hoisted index by the array's
        // element width), so unlike the passes above it isn't an
        // Optimizer - see AddressHoisting.h.
        rcc::AddressHoisting addrHoist;
        addrHoist.run(irProg, backend.typeWidths(), srcPath, verbose);
        // After AddressHoisting (not before it): on a target where a
        // repeated Local/Param read costs real instructions (see
        // Codegen.h's own isLocalReadExpensive()), the hoisted base-
        // address temp AddressHoisting just introduced is itself
        // exactly the kind of candidate this closes - re-read 2+
        // times by the same loop/statements that needed hoisting in
        // the first place, and (since AddressHoisting.cpp's own
        // makeAddrTemp() marks it `const`) always safe to cache. A
        // no-op on every target that doesn't override that hook
        // (false by default - see LocalCSE.h's own comment).
        cse.runWithExpensiveVarCache(irProg, srcPath, verbose, backend);
        // After the above for the same canonicalization reason; narrow
        // enough (see InductionNonNegative.h) that ordering relative to
        // them doesn't actually matter beyond that.
        rcc::InductionNonNegative indNonNeg;
        indNonNeg.run(irProg, srcPath, verbose);
        // After InductionNonNegative so a slot it already proved
        // non-negative is skipped here too (see GuardNonNegative.h) -
        // the two passes recognize disjoint idioms, so ordering between
        // them otherwise doesn't matter.
        rcc::GuardNonNegative guardNonNeg;
        guardNonNeg.run(irProg, srcPath, verbose);
        // Before DeadCodeElimination, so a LocalDecl this pass strips down
        // to a bare, unread declaration looks unused to it too.
        rcc::DeadStoreElimination dse;
        dse.run(irProg, srcPath, verbose);
        rcc::DeadCodeElimination dce;
        dce.run(irProg, srcPath, verbose);
        // LocalCSE may have introduced new locals after buildIR() already
        // assigned frame offsets once.
        rcc::recomputeFrameLayout(irProg, backend.typeWidths());
        // Only when this compile sees the entire program: dropping a
        // function/global's own definition is only safe once every
        // reference to it is known, which --format=coff's separate
        // compilation doesn't guarantee.
        if (!allowExternal) {
            rcc::IdenticalCodeFolding icf;
            icf.run(irProg, srcPath, verbose);
            rcc::UnusedGlobalElimination uge;
            uge.run(irProg, srcPath, verbose);
        }
    }

    rcc::validateIRSyntax(irProg);

    if (dumpIr) writeToBuildDir(baseName(srcPath) + ".ir", rcc::printIR(irProg, srcPath));

    std::string asmText = backend.generate(irProg, /*objectMode=*/allowExternal);
    if (dumpAsm) {
        std::map<std::string, std::string> perFile = backend.perFileAsm();
        auto it = perFile.find(srcPath);
        if (it != perFile.end()) {
            if (dumpAsmTextOut) {
                *dumpAsmTextOut = it->second;
            } else {
                writeToBuildDir(baseName(srcPath) + backend.sourceExtension(), it->second);
            }
        }
    }
    return asmText;
}

// Assembles `asmText` into `format`; "asm" is a no-op. Every backend
// assembles every format it lists in assembledFormats() in-process (see
// Codegen.h's own assembleInProcess()) - there's no external assembler
// fallback.
std::string assembleOne(const rcc::Backend &backend, const std::string &asmText, const std::string &format) {
    if (format == "asm") return asmText;

    if (std::optional<std::string> result = backend.assembleInProcess(asmText, format)) return *result;

    throw std::runtime_error("internal: " + backend.name() + " backend has no in-process assembler for format '" +
                               format + "'");
}

}  // namespace

void writeResult(const std::string &outPath, const std::string &content) {
    if (outPath.empty()) {
        std::cout << content;
    } else {
        std::ofstream out(outPath, std::ios::binary);
        out << content;
    }
}

int main(int argc, char **argv) {
    std::string target = "pdp7";
    std::string format = "asm";
    std::string outPath;
    std::string systemLinker = "ld";
    bool systemLinkerSet = false;
    std::vector<std::string> srcPaths;
    std::vector<std::string> includePaths;
    std::vector<std::string> systemLinkInputs;
    bool targetSet = false;
    bool formatSet = false;
    std::string platformName;
    bool platformSet = false;
    bool hosted = false;
    bool windowsHosted = false;
    bool macosHosted = false;
    std::string windowsLinkerKind = "mingw";
    bool windowsLinkerKindSet = false;
    bool librarySearchOptions = false;
    bool optimize = false;
    bool dumpIr = false;
    bool dumpAsm = false;
    bool dumpDebugMap = false;
    bool verbose = false;
    bool link = false;
    bool gcSections = false;
    std::optional<uint32_t> baseAddressWords;
    std::vector<std::string> userDefines;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        auto takeValue = [&](const std::string &flag) -> std::string {
            if (arg.size() > flag.size() && arg.compare(0, flag.size(), flag) == 0) return arg.substr(flag.size());
            return "";
        };
        std::string v;
        if (!(v = takeValue("--target=")).empty()) {
            target = v;
            targetSet = true;
        } else if (!(v = takeValue("--format=")).empty()) {
            format = v;
            formatSet = true;
        } else if (!(v = takeValue("--platform=")).empty()) {
            platformName = v;
            platformSet = true;
        } else if (!(v = takeValue("--out=")).empty()) {
            outPath = v;
        } else if (!(v = takeValue("--linker=")).empty()) {
            systemLinker = v;
            systemLinkerSet = true;
        } else if (!(v = takeValue("--windows-linker=")).empty()) {
            windowsLinkerKind = v;
            windowsLinkerKindSet = true;
        } else if (arg == "--list-platforms") {
            listPlatforms();
            return 0;
        } else if (arg == "-L" || arg == "-l") {
            if (i + 1 >= argc) {
                std::cerr << arg << " requires a value\n";
                return 1;
            }
            systemLinkInputs.push_back(arg);
            systemLinkInputs.push_back(argv[++i]);
            librarySearchOptions = true;
        } else if (arg.size() > 2 && (arg.compare(0, 2, "-L") == 0 || arg.compare(0, 2, "-l") == 0)) {
            systemLinkInputs.push_back(arg);
            librarySearchOptions = true;
        } else if (arg == "-I") {
            if (i + 1 >= argc) {
                std::cerr << arg << " requires a value\n";
                return 1;
            }
            includePaths.push_back(argv[++i]);
        } else if (arg.size() > 2 && arg.compare(0, 2, "-I") == 0) {
            includePaths.push_back(arg.substr(2));
        } else if (arg == "-D") {
            if (i + 1 >= argc) {
                std::cerr << arg << " requires a value\n";
                return 1;
            }
            userDefines.push_back(argv[++i]);
        } else if (arg.size() > 2 && arg.compare(0, 2, "-D") == 0) {
            userDefines.push_back(arg.substr(2));
        } else if (arg == "--optimize") {
            optimize = true;
        } else if (arg == "--dump-ir") {
            dumpIr = true;
        } else if (arg == "--dump-asm") {
            dumpAsm = true;
        } else if (arg == "--debug-map") {
            dumpDebugMap = true;
        } else if (arg == "--verbose") {
            verbose = true;
        } else if (arg == "--link") {
            link = true;
        } else if (arg == "--gc-sections") {
            gcSections = true;
        } else if (!(v = takeValue("--base=")).empty()) {
            std::string numeric = v;
            int radix = 10;
            if (!numeric.empty() && numeric[0] == '$') {
                numeric.erase(0, 1);
                radix = 16;
            } else if (numeric.size() > 2 && numeric[0] == '0' &&
                       (numeric[1] == 'x' || numeric[1] == 'X')) {
                radix = 16;
            }
            try {
                size_t pos = 0;
                unsigned long parsed = std::stoul(numeric, &pos, radix);
                if (pos != numeric.size()) {
                    throw std::invalid_argument(numeric);
                }
                baseAddressWords = static_cast<uint32_t>(parsed);
            } catch (const std::exception &) {
                std::cerr << "--base must be a decimal or hex (0x../$..) word address, got '" << v << "'\n";
                return 1;
            }
        } else if (arg == "-h" || arg == "--help") {
            usage(argv[0]);
            return 0;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "unknown option: " << arg << "\n";
            usage(argv[0]);
            return 1;
        } else {
            srcPaths.push_back(arg);
            systemLinkInputs.push_back(arg);
        }
    }

    if (srcPaths.empty()) {
        usage(argv[0]);
        return 1;
    }

    // --platform is pure sugar over --target/--format, resolved to exactly
    // those two before anything else below ever sees it - never a separate
    // code path past this point.
    if (platformSet) {
        if (targetSet || formatSet) {
            std::cerr << "--platform can't be combined with --target or --format - pick one\n";
            return 1;
        }
        std::vector<Platform> platforms = allPlatforms();
        auto it = std::find_if(platforms.begin(), platforms.end(),
                                [&](const Platform &p) { return p.name == platformName; });
        if (it == platforms.end()) {
            std::cerr << "unknown --platform '" << platformName << "' - see --list-platforms for every valid name\n";
            return 1;
        }
        target = it->target;
        if (!it->format.empty()) {
            // A platform name's format describes the FINAL product, which
            // only exists once every file is linked - it says nothing
            // about how to compile any one file along the way. So in
            // compile mode (no --link yet), the same --platform=<name>
            // used for the eventual --link step also works unchanged for
            // every earlier `--format=coff` compile step: assume `coff`
            // (the one real relocatable object format every target with
            // a TargetLinker can compile to) instead of the platform's
            // own final format, which is only honored once --link is
            // actually given. A target with no TargetLinker at all
            // (pdp1/tms320c6713 - see allPlatforms()) has no `coff` to
            // assume, so its own single format is used as-is either way.
            std::unique_ptr<rcc::Backend> platformBackend = makeBackend(target);
            std::vector<std::string> compileFormats = platformBackend->assembledFormats();
            bool hasCoff = std::find(compileFormats.begin(), compileFormats.end(), "coff") != compileFormats.end();
            format = (!link && hasCoff) ? "coff" : it->format;
            formatSet = true;
        }
    }

    // Normalizes --target=<target>-<host> into plain `target` plus the
    // hosted/windowsHosted/macosHosted bools the rest of this function
    // branches on, and derives --format from the host when the caller
    // didn't give one explicitly (each non-"none" host has exactly one
    // format).
    {
        ParsedTarget parsed = parseTargetTriple(target);
        target = parsed.target;
        hosted = parsed.host != "none";
        windowsHosted = parsed.host == "windows";
        macosHosted = parsed.host == "macos";
        std::vector<std::string> validHosts = hostsFor(target);
        if (std::find(validHosts.begin(), validHosts.end(), parsed.host) == validHosts.end()) {
            std::cerr << "'" << target << "-" << parsed.host << "' is not a supported triple; " << target
                       << " supports:";
            for (const auto &host : validHosts) std::cerr << " " << target << "-" << host;
            std::cerr << "\n";
            return 1;
        }
        if (hosted) {
            std::string derivedFormat = parsed.host == "linux" ? "elf" : parsed.host == "windows" ? "coff" : "macho";
            if (formatSet && format != derivedFormat) {
                std::cerr << "--format=" << format << " doesn't match '" << target << "-" << parsed.host
                           << "' (expected --format=" << derivedFormat << ")\n";
                return 1;
            }
            format = derivedFormat;
        }
    }

    if (windowsLinkerKind != "msvc" && windowsLinkerKind != "mingw") {
        std::cerr << "--windows-linker must be 'msvc' or 'mingw'\n";
        return 1;
    }
    if (windowsLinkerKindSet && !windowsHosted) {
        std::cerr << "--windows-linker is only valid with --target=i386-windows\n";
        return 1;
    }
    if (windowsLinkerKindSet && !link) {
        std::cerr << "--windows-linker requires --link\n";
        return 1;
    }
    if (!link && (hosted || systemLinkerSet || librarySearchOptions)) {
        if (librarySearchOptions) {
            std::cerr << "-L/-l are only valid with --link and a hosted --target (e.g. --target=i386-linux)\n";
            return 1;
        }
        if (systemLinkerSet) {
            std::cerr << "--linker is only valid with --link and a hosted --target (e.g. --target=i386-linux)\n";
            return 1;
        }
    }
    if (link && (librarySearchOptions || systemLinkerSet) && !hosted) {
        std::cerr << "-L/-l/--linker require --link and a hosted --target (e.g. --target=i386-linux)\n";
        return 1;
    }
    if (!includePaths.empty() && link) {
        std::cerr << "-I is a compile-mode flag (it feeds the preprocessor) and can't be used with --link\n";
        return 1;
    }
    if (!userDefines.empty() && link) {
        std::cerr << "-D is a compile-mode flag (it feeds the preprocessor) and can't be used with --link\n";
        return 1;
    }
    if (gcSections && !link) {
        std::cerr << "--gc-sections requires --link\n";
        return 1;
    }
    if (gcSections && hosted) {
        std::cerr << "--gc-sections is only valid with --link and a non-hosted --target (e.g. --target=pdp7)\n";
        return 1;
    }
    if (baseAddressWords && !link) {
        std::cerr << "--base requires --link\n";
        return 1;
    }
    if (baseAddressWords && target != "pdp7" && target != "6502" && target != "65c02" && target != "atari2600" &&
        target != "2a03" && target != "5200" && target != "z80" && target != "z80-zx81" && target != "z180" &&
        target != "cortex-m33" && target != "i386-pcbios") {
        std::cerr << "--base is only supported for --target=pdp7/6502/65c02/atari2600/2a03/5200/z80/z80-zx81/z180/cortex-m33/i386-pcbios right now\n";
        return 1;
    }

    // --link mode: merging .o files (TargetLinker) and writing the result
    // in a given format (FileFormatWriter) are decoupled; `target` picks
    // the first, `format` the second.
    if (link) {
        if (hosted) {
            if (srcPaths.empty()) {
                std::cerr << "--link with a hosted --target requires at least one object or library input\n";
                return 1;
            }
            try {
                std::string output = outPath.empty() ? "a.out" : outPath;
                if (systemLinkerSet || windowsLinkerKindSet) {
                    throw std::runtime_error("--linker and --windows-linker are unsupported: hosted linking is internal");
                }
                rcc::HostedTarget hostedTarget = windowsHosted ? rcc::HostedTarget::WindowsI386 :
                                                macosHosted ? rcc::HostedTarget::MacOSArm64 :
                                                              rcc::HostedTarget::LinuxI386;
                rcc::linkHosted(systemLinkInputs, hostedTarget, output);
            } catch (const std::exception &e) {
                std::cerr << e.what() << "\n";
                return 1;
            }
            return 0;
        }
        std::unique_ptr<rcc::TargetLinker> linker = makeLinker(target, baseAddressWords);
        if (!linker) {
            std::cerr << "unknown --target '" << target << "' (known targets: " << knownTargetsList() << ")\n";
            return 1;
        }
        std::vector<std::string> linkFormats = linker->outputFormats();
        bool formatOk = false;
        for (const auto &f : linkFormats) formatOk = formatOk || format == f;
        if (!formatOk) {
            std::cerr << "unknown --format '" << format << "' for --link --target=" << target << " (valid:";
            for (const auto &f : linkFormats) std::cerr << " " << f;
            std::cerr << ")\n";
            return 1;
        }
        auto outKind = rcc::fileFormatKindFromName(format);
        // formatOk above already confirmed format names a real FileFormatKind.
        std::unique_ptr<rcc::FileFormatWriter> writer = rcc::makeFileFormatWriter(*outKind);
        try {
            std::vector<rcc::ObjectFile> objects;
            for (const std::string &path : srcPaths) {
                std::ifstream in(path, std::ios::binary);
                if (!in) throw std::runtime_error("could not read object file '" + path + "'");
                std::ostringstream ss;
                ss << in.rdbuf();
                std::string bytes = ss.str();
                // Sniffed from leading bytes, not assumed to be COFF, so
                // objects compiled with different --format choices can
                // still be linked together.
                rcc::FileFormatKind kind = rcc::detectFileFormat(bytes);
                rcc::ObjectFile obj = rcc::makeFileFormatReader(kind)->read(bytes);
                if (dumpDebugMap) readDebugMapPreLink(path, obj);
                objects.push_back(std::move(obj));
            }
            rcc::ObjectFile linked = linker->merge(objects, gcSections);
            // The ZX81 executes an opcode fetched from $8000-$FFFF as a NOP (video output).
            if (target == "z80-zx81" && linked.base + linked.textBytes.size() > 0x8000) {
                std::cerr << "z80-zx81 image ends at $" << std::hex << (linked.base + linked.textBytes.size())
                          << std::dec << ", past $8000; ZX81 code must lie below $8000\n";
                return 1;
            }
            writeResult(outPath, writer->write(linked));
            if (dumpDebugMap && !linked.debugFiles.empty()) {
                std::string out = outPath.empty() ? "a.out" : outPath;
                size_t slash = out.find_last_of('/');
                std::string stem = (slash == std::string::npos) ? out : out.substr(slash + 1);
                size_t dot = stem.find_last_of('.');
                if (dot != std::string::npos) stem = stem.substr(0, dot);
                writeToBuildDir(stem + ".dbgmap", formatLinkedDebugMap(linked));
            }
        } catch (const std::exception &e) {
            std::cerr << e.what() << "\n";
            return 1;
        }
        return 0;
    }

    // --- ordinary compile mode. ---
    std::unique_ptr<rcc::Backend> backend = makeBackend(target);
    if (!backend) {
        std::cerr << "unknown --target '" << target << "' (known targets: " << knownTargetsList() << ")\n";
        return 1;
    }
    if (hosted) {
        auto *i386 = dynamic_cast<rcc::I386Codegen *>(backend.get());
        if (i386) {
            i386->setHostedAbi(true);
            i386->setWindowsAbi(windowsHosted);
        }
        if (auto *arm64 = dynamic_cast<rcc::Arm64Codegen *>(backend.get())) arm64->setHostedAbi(macosHosted);
    }

    std::vector<std::string> assembledFormats = backend->assembledFormats();
    bool formatOk = format == "asm";
    for (const auto &f : assembledFormats) formatOk = formatOk || format == f;
    if (!formatOk) {
        std::cerr << "unknown --format '" << format << "' for --target=" << target << " (valid: asm";
        for (const auto &f : assembledFormats) std::cerr << ", " << f;
        std::cerr << ")\n";
        return 1;
    }

    // Single-file images use plain `z80`'s entry ($8000, SP $FF00), which a ZX81 can't run; only
    // Zx81LinkerFactory's entry object starts a program from BASIC.
    if (target == "z80-zx81" && format != "asm" && !backend->isObjectFormat(format)) {
        std::cerr << "--target=z80-zx81 --format=" << format
                  << " needs --link: compile with --format=coff, then link with --link --format=" << format << "\n";
        return 1;
    }

    // Real separate compilation is the only way to combine more than one
    // source file; any other format takes exactly one.
    if (!backend->isObjectFormat(format) && srcPaths.size() != 1) {
        std::cerr << "--format=" << format << " takes exactly one source file (got " << srcPaths.size()
                   << ") - compile each file as an object format, then --link them together; see --help\n";
        return 1;
    }
    if (backend->isObjectFormat(format) && srcPaths.size() > 1 && !outPath.empty()) {
        std::cerr << "--out can't be used with --format=" << format
                   << " and more than one input file - each file gets its "
                      "own build/<name>.o\n";
        return 1;
    }

    // Each target predefines its own macro (e.g. __PDP7__) for
    // #ifdef-style conditional code. An alias target (8088, 65c02,
    // mc68328, r4000, cortex-m4/m7, 8051/8052/8031/8032's siblings,
    // atari2600, 2a03, vax750/730/725/782/784/785) defines both its base
    // target's macro and its own, so source gated on either the generic
    // or the specific name keeps working.
    std::map<std::string, std::string> predefinedMacros;
    if (target == "pdp1") {
        predefinedMacros["__PDP1__"] = "1";
    } else if (target == "pdp7") {
        predefinedMacros["__PDP7__"] = "1";
    } else if (target == "8086") {
        predefinedMacros["__8086__"] = "1";
    } else if (target == "8088") {
        predefinedMacros["__8086__"] = "1";
        predefinedMacros["__8088__"] = "1";
    } else if (target == "8086-dos") {
        predefinedMacros["__8086__"] = "1";
        predefinedMacros["__MSDOS__"] = "1";
    } else if (target == "i286") {
        predefinedMacros["__8086__"] = "1";
        predefinedMacros["__80286__"] = "1";
    } else if (target == "i286-dos") {
        predefinedMacros["__8086__"] = "1";
        predefinedMacros["__80286__"] = "1";
        predefinedMacros["__MSDOS__"] = "1";
    } else if (target == "6502") {
        predefinedMacros["__6502__"] = "1";
    } else if (target == "atari2600") {
        predefinedMacros["__6502__"] = "1";
        predefinedMacros["__ATARI2600__"] = "1";
    } else if (target == "2a03") {
        predefinedMacros["__6502__"] = "1";
        predefinedMacros["__2A03__"] = "1";
    } else if (target == "5200") {
        predefinedMacros["__6502__"] = "1";
        predefinedMacros["__ATARI5200__"] = "1";
    } else if (target == "65c02") {
        predefinedMacros["__6502__"] = "1";
        predefinedMacros["__65C02__"] = "1";
    } else if (target == "68000") {
        predefinedMacros["__68000__"] = "1";
    } else if (target == "68010") {
        predefinedMacros["__68000__"] = "1";
        predefinedMacros["__68010__"] = "1";
    } else if (target == "68010-sun2") {
        predefinedMacros["__68000__"] = "1";
        predefinedMacros["__68010__"] = "1";
        predefinedMacros["__SUN2__"] = "1";
    } else if (target == "68000-amiga") {
        predefinedMacros["__68000__"] = "1";
        predefinedMacros["__AMIGA__"] = "1";
    } else if (target == "tms9900") {
        predefinedMacros["__TMS9900__"] = "1";
    } else if (target == "mc68328") {
        predefinedMacros["__68000__"] = "1";
        predefinedMacros["__MC68328__"] = "1";
    } else if (target == "msp430x") {
        predefinedMacros["__MSP430X__"] = "1";
    } else if (target == "pdp11") {
        predefinedMacros["__PDP11__"] = "1";
    } else if (target == "z8000") {
        predefinedMacros["__Z8000__"] = "1";
    } else if (target == "cp1610" || target == "cp1610-intv") {
        predefinedMacros["__CP1610__"] = "1";
    } else if (target == "pdp10") {
        predefinedMacros["__PDP10__"] = "1";
    } else if (target == "8080") {
        predefinedMacros["__8080__"] = "1";
    } else if (target == "z80") {
        predefinedMacros["__Z80__"] = "1";
    } else if (target == "z80-coleco") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__COLECO__"] = "1";
    } else if (target == "z80-gamegear") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__GAMEGEAR__"] = "1";
    } else if (target == "z80-sms") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__SMS__"] = "1";
    } else if (target == "z80-msx") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__MSX__"] = "1";
    } else if (target == "z80-msx2") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__MSX__"] = "1";
        predefinedMacros["__MSX2__"] = "1";
    } else if (target == "z80-kaypro") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__KAYPRO__"] = "1";
        predefinedMacros["__CPM__"] = "1";
    } else if (target == "z80-sordm5") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__SORDM5__"] = "1";
    } else if (target == "z80-mtx") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__MTX__"] = "1";
    } else if (target == "z80-lynx") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__LYNX__"] = "1";
    } else if (target == "z80-einstein") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__EINSTEIN__"] = "1";
        predefinedMacros["__CPM__"] = "1";
    } else if (target == "z80-zx81") {
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__ZX81__"] = "1";
    } else if (target == "z180") {
        // The Z180 assembles the Z80's full documented instruction set unchanged (plus its own
        // 13 extra mnemonics - see Z180Assembler.h), so code written for plain `z80` builds
        // unmodified here too; __Z80__ is defined alongside __Z180__ for exactly that reason,
        // the same way every `z80-<machine>` target above defines __Z80__ alongside its own
        // machine macro.
        predefinedMacros["__Z80__"] = "1";
        predefinedMacros["__Z180__"] = "1";
    } else if (target == "w65816") {
        predefinedMacros["__W65816__"] = "1";
    } else if (target == "sm83-gameboy") {
        predefinedMacros["__SM83__"] = "1";
        predefinedMacros["__GAMEBOY__"] = "1";
    } else if (target == "6809") {
        predefinedMacros["__6809__"] = "1";
    } else if (target == "6809-vectrex") {
        predefinedMacros["__6809__"] = "1";
        predefinedMacros["__VECTREX__"] = "1";
    } else if (target == "8008") {
        predefinedMacros["__8008__"] = "1";
    } else if (target == "stm8") {
        predefinedMacros["__STM8__"] = "1";
    } else if (target == "stm32") {
        predefinedMacros["__STM32__"] = "1";
    } else if (target == "i386") {
        predefinedMacros["__I386__"] = "1";
    } else if (target == "i386-pcbios") {
        predefinedMacros["__I386__"] = "1";
        predefinedMacros["__I386_PCBIOS__"] = "1";
    } else if (target == "i486") {
        predefinedMacros["__I386__"] = "1";
        predefinedMacros["__I486__"] = "1";
    } else if (target == "i586") {
        predefinedMacros["__I386__"] = "1";
        predefinedMacros["__I486__"] = "1";
        predefinedMacros["__I586__"] = "1";
    } else if (target == "m16c" || target == "m30626fjpfp") {
        predefinedMacros["__M16C__"] = "1";
        if (target == "m30626fjpfp") predefinedMacros["__M30626FJPFP__"] = "1";
    } else if (target == "m32c") {
        predefinedMacros["__M32C__"] = "1";
    } else if (target == "r32c") {
        predefinedMacros["__R32C__"] = "1";
    } else if (target == "pic16") {
        predefinedMacros["__PIC16__"] = "1";
    } else if (target == "pic18") {
        predefinedMacros["__PIC18__"] = "1";
    } else if (target == "r10000") {
        predefinedMacros["__R10000__"] = "1";
    } else if (target == "r4000") {
        predefinedMacros["__R10000__"] = "1";
        predefinedMacros["__R4000__"] = "1";
    } else if (target == "riscv32") {
        predefinedMacros["__riscv"] = "1";
        predefinedMacros["__riscv32__"] = "1";
    } else if (target == "riscv64") {
        predefinedMacros["__riscv"] = "1";
        predefinedMacros["__riscv64__"] = "1";
    } else if (target == "cortex-m3") {
        predefinedMacros["__CORTEX_M3__"] = "1";
    } else if (target == "cortex-m4" || target == "cortex-m7") {
        predefinedMacros["__CORTEX_M3__"] = "1";
        predefinedMacros[target == "cortex-m4" ? "__CORTEX_M4__" : "__CORTEX_M7__"] = "1";
    } else if (target == "cortex-m33") {
        predefinedMacros["__CORTEX_M3__"] = "1";
        predefinedMacros["__CORTEX_M33__"] = "1";
    } else if (target == "8051" || target == "8052" || target == "8031" || target == "8032") {
        predefinedMacros["__MCS51__"] = "1";
        if (target == "8051") predefinedMacros["__8051__"] = "1";
        else if (target == "8052") predefinedMacros["__8052__"] = "1";
        else if (target == "8031") predefinedMacros["__8031__"] = "1";
        else predefinedMacros["__8032__"] = "1";
    } else if (target == "armv7a") {
        predefinedMacros["__ARMV7A__"] = "1";
    } else if (target == "armv8a") {
        predefinedMacros["__ARMV8A__"] = "1";
        predefinedMacros["__aarch64__"] = "1";
    } else if (target == "powerpc") {
        predefinedMacros["__POWERPC__"] = "1";
        predefinedMacros["__ppc__"] = "1";
    } else if (target == "sparc") {
        predefinedMacros["__SPARC__"] = "1";
        predefinedMacros["__sparc__"] = "1";
    } else if (isVaxTarget(target)) {
        predefinedMacros["__VAX__"] = "1";
        predefinedMacros["__vax__"] = "1";
        std::string specific = target;
        std::transform(specific.begin(), specific.end(), specific.begin(),
                        [](unsigned char c) { return std::toupper(c); });
        std::replace(specific.begin(), specific.end(), '-', '_');  // vax-KA780 -> VAX_KA780
        predefinedMacros["__" + specific + "__"] = "1";
    } else if (target == "ns32k") {
        predefinedMacros["__NS32K__"] = "1";
        predefinedMacros["__ns32k__"] = "1";
    } else if (target == "avr") {
        predefinedMacros["__AVR__"] = "1";
        predefinedMacros["__AVR_ATmega328P__"] = "1";
    } else if (target == "alpha") {
        predefinedMacros["__ALPHA__"] = "1";
        predefinedMacros["__alpha__"] = "1";
    } else if (target == "saturn") {
        predefinedMacros["__SATURN__"] = "1";
    } else if (target == "tms320c6713") {
        predefinedMacros["__TMS320C6713__"] = "1";
        predefinedMacros["__tms320c6713__"] = "1";
    } else if (target == "esp8266") {
        predefinedMacros["__ESP8266__"] = "1";
        predefinedMacros["__esp8266__"] = "1";
    } else if (target == "parrotvm") {
        predefinedMacros["__PARROTVM__"] = "1";
    } else if (target == "moarvm") {
        predefinedMacros["__MOARVM__"] = "1";
    } else if (target == "vex") {
        predefinedMacros["__VEX__"] = "1";
    }

    // `-D NAME` / `-DNAME` / `-DNAME=VALUE`: applied after every target's own built-in macros
    // above, so a user `-D` can override one of those (e.g. `-D__68000__=0`) the same way a
    // real C compiler's own `-D` takes precedence over its predefined macros.
    for (const std::string &def : userDefines) {
        size_t eq = def.find('=');
        std::string name = eq == std::string::npos ? def : def.substr(0, eq);
        std::string value = eq == std::string::npos ? "1" : def.substr(eq + 1);
        if (name.empty()) {
            std::cerr << "-D needs a macro name, got '" << def << "'\n";
            return 1;
        }
        predefinedMacros[name] = value;
    }

    // An external reference is allowed under a real object format for this
    // backend, and a hard compile error under any other format.
    bool allowExternal = backend->isObjectFormat(format);

    if (allowExternal && srcPaths.size() > 1) {
        // Each file needs its own fresh Backend instance, not the shared
        // `backend` above: generate() accumulates output in member
        // variables never reset between calls, so reusing one instance
        // would leak each file's generated text into the next one's object.
        try {
            for (const std::string &srcPath : srcPaths) {
                std::unique_ptr<rcc::Backend> fileBackend = makeBackend(target);
                if (hosted) {
                    auto *i386 = dynamic_cast<rcc::I386Codegen *>(fileBackend.get());
                    if (i386) {
                        i386->setHostedAbi(true);
                        i386->setWindowsAbi(windowsHosted);
                    }
                    if (auto *arm64 = dynamic_cast<rcc::Arm64Codegen *>(fileBackend.get())) {
                        arm64->setHostedAbi(macosHosted);
                    }
                }
                if (dumpDebugMap) fileBackend->setDebugMapEnabled(true);
                std::string asmText =
                    compileOneFile(srcPath, predefinedMacros, includePaths, *fileBackend, allowExternal, optimize,
                                    dumpIr, dumpAsm, verbose);
                std::string bytes = assembleOne(*fileBackend, asmText, format);
                if (dumpDebugMap) {
                    writeDebugMapPreLink("build/" + baseName(srcPath) + ".o",
                                          fileBackend->debugMapPreLink(asmText, srcPath));
                }
                writeToBuildDir(baseName(srcPath) + ".o", bytes, /*binary=*/true);
            }
        } catch (const std::exception &e) {
            std::cerr << e.what() << "\n";
            return 1;
        }
        return 0;
    }

    // --dump-ir writes build/<name>.ir, always IR text distinct from any real program output,
    // so an --out naming that same file would silently lose the dump to whichever write lands
    // second - checked before compiling even starts. --dump-asm is checked separately, after
    // compiling (see below): for a backend whose "assembly" text already is the real program
    // (e.g. --target=parrotvm's --format=raw, a PIR text file with no further binary encoding),
    // --dump-asm and --out naming the same path is the intended, lossless behavior (see
    // tests/run_parrotvm_tests.sh's own "dump_asm" case), not a collision.
    if (!outPath.empty() && dumpIr) {
        std::error_code ec1, ec2;
        auto a = std::filesystem::weakly_canonical(
            std::filesystem::absolute("build/" + baseName(srcPaths[0]) + ".ir", ec1), ec1);
        auto b = std::filesystem::weakly_canonical(std::filesystem::absolute(outPath, ec2), ec2);
        if (!ec1 && !ec2 && a == b) {
            std::cerr << "--out=" << outPath << " is the file --dump-ir writes; choose another output path\n";
            return 1;
        }
    }

    // Exactly one input file, any format, defaulting to build/<name>.o
    // when --out is omitted for an object format.
    try {
        if (dumpDebugMap) backend->setDebugMapEnabled(true);
        // `dumpAsmText` defers the actual build/<name><ext> write (instead of
        // compileOneFile() writing it immediately) until after the collision
        // check just below has a chance to refuse the compile - otherwise
        // that file would be left on disk even though the compile it belongs
        // to was rejected.
        std::optional<std::string> dumpAsmText;
        std::string asmText =
            compileOneFile(srcPaths[0], predefinedMacros, includePaths, *backend, allowExternal, optimize, dumpIr,
                            dumpAsm, verbose, &dumpAsmText);
        std::string bytes = assembleOne(*backend, asmText, format);
        // See the --dump-ir check above's own comment: --dump-asm colliding with --out is only
        // a real loss when the two writes would actually differ - for a backend whose assembled
        // output is the same text as the dump (parrotvm's --format=raw), the second write is a
        // no-op repeat, not a silent overwrite.
        if (dumpAsm && !outPath.empty() && bytes != asmText) {
            std::error_code ec1, ec2;
            auto a = std::filesystem::weakly_canonical(
                std::filesystem::absolute("build/" + baseName(srcPaths[0]) + backend->sourceExtension(), ec1), ec1);
            auto b = std::filesystem::weakly_canonical(std::filesystem::absolute(outPath, ec2), ec2);
            if (!ec1 && !ec2 && a == b) {
                std::cerr << "--out=" << outPath << " is the file --dump-asm writes; choose another output path\n";
                return 1;
            }
        }
        if (dumpAsmText) writeToBuildDir(baseName(srcPaths[0]) + backend->sourceExtension(), *dumpAsmText);
        if (dumpDebugMap && !allowExternal) {
            if (std::optional<std::string> dbg = backend->debugMap(asmText, format, srcPaths[0])) {
                writeToBuildDir(baseName(srcPaths[0]) + ".dbgmap", *dbg);
            }
        }
        if (backend->isObjectFormat(format) && outPath.empty()) {
            if (dumpDebugMap) {
                writeDebugMapPreLink("build/" + baseName(srcPaths[0]) + ".o",
                                      backend->debugMapPreLink(asmText, srcPaths[0]));
            }
            writeToBuildDir(baseName(srcPaths[0]) + ".o", bytes, /*binary=*/true);
        } else {
            if (dumpDebugMap && allowExternal) {
                writeDebugMapPreLink(outPath, backend->debugMapPreLink(asmText, srcPaths[0]));
            }
            writeResult(outPath, bytes);
        }
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
