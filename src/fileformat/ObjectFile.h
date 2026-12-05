#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace rcc {

// `value` is a byte offset from `.text` start (absolute address once linked is `base + value`),
// except when `isData` is set. `isDefined=false` is a forward reference a linker must resolve
// (COFF SectionNumber=0 convention).
//
// `isData` marks a symbol outside `.text`. Before linking, Harvard targets use a byte offset into
// the data-space reservation (`ObjectFile::dataSize`); Mach-O uses an offset into `dataBytes`, or
// into `dataSize` when `isBss` is set. `isBss` distinguishes zero-fill storage from initialized
// bytes. Once linked, Harvard data-symbol values are already absolute.
// `isRoot` marks a symbol `--gc-sections` must keep even if nothing in the kept call graph
// references it - e.g. a function placed at a fixed address (`@addr`) to be entered solely from
// outside rcc's own compiled output, such as a hand-assembled vector table jumping to it.
struct ObjSymbol {
    std::string name;
    uint32_t value = 0;
    bool isDefined = true;
    bool isData = false;
    bool isBss = false;
    bool isRoot = false;
};

// A place in `.text` needing a patch once `symbolName`'s address is known. `type` is a
// backend-defined relocation-kind code, opaque to this struct and to file-format readers/writers;
// only the linker (Linker.h) interprets it. Empty once linked.
struct ObjRelocation {
    uint32_t offset = 0;
    std::string symbolName;
    uint16_t type = 0;
};

// One `--debug-map` line record, pre-link: `offset` is relative to this object's own `.text`
// start (org 0), the same basis `ObjSymbol::value` uses pre-link. Never produced except when
// `--debug-map` was given for an object-format compile (see Backend::debugMapPreLink()).
// `fileId` is meaningless pre-link (every pre-link object has exactly one source file, the
// FILE/LINE format's own implicit id 1) - TargetLinker::merge() assigns each input object's
// `debugSourceFile` its own slot in the merged `ObjectFile::debugFiles` and rewrites every one
// of that object's own `ObjDebugLine::fileId` to match, since several linked objects can each
// carry their own debug info (though the common case - a runtime library with none at all -
// never does).
struct ObjDebugLine {
    uint32_t offset = 0;
    uint32_t line = 0;
    uint32_t fileId = 1;
};

// One compiled translation unit, or, once linked, one whole program: the neutral model every
// FileFormatWriter/FileFormatReader (FileFormat.h) and every TargetLinker (Linker.h) operates on
// instead of touching a real COFF/ELF/Mach-O/etc. layout directly. Linked is distinguished by
// having no relocations left and every symbol `isDefined`.
//
// `textBytes` and `dataBytes` hold the code and initialized data section contents where the
// object format keeps them separate. `dataSize` reserves zero-fill data space; `dataBytes`
// contains initialized data and is empty when the format has no separate data section.
//
// `unitBits`/`base` are meaningless pre-link (`.text` is always byte-addressed from `org 0`
// regardless of target). Once linked, `unitBits` is the real hardware addressable-unit width
// (pdp7: 18, packed as 3 bytes/word big-endian), and `base` is the load address of `.text` byte/
// word 0. A linked `ObjSymbol::value` stays relative to `.text` start, not absolute (add `base`
// yourself), except for an `isData` symbol, whose value is already absolute.
struct ObjectFile {
    uint16_t machineType = 0;
    std::vector<uint8_t> textBytes;
    std::vector<uint8_t> dataBytes;
    uint32_t dataSize = 0;
    std::vector<ObjSymbol> symbols;
    std::vector<ObjRelocation> relocations;
    uint32_t unitBits = 8;
    uint32_t base = 0;
    uint32_t textAlignment = 1;

    // Byte offsets into a linked `textBytes` where an absolute address was patched in during
    // linking, populated only when the target linker's own config opted in
    // (GenericLinkerConfig::positionIndependentRelocTypes) - a position-independent output
    // format (e.g. Amiga's hunk writer) needs these to emit real runtime relocation records,
    // since the OS picks the actual load address and these fields must be adjusted once it
    // does. Empty, and ignored, for every other format.
    std::vector<uint32_t> relocatedOffsets;

    // `--debug-map` side data, loaded from this object's `.dbgpre` sidecar file (never from the
    // object format itself - see main.cpp's own --link handling), not populated by any
    // FileFormatReader. Empty (debugSourceFile.empty()) when this object has none, which is the
    // common case: a runtime library compiled without --debug-map simply has no sidecar.
    // `debugSymbolNames` is a subset of `symbols` (by name) to report as a SYM record rather than
    // every linker-visible symbol - see Backend::debugMapPreLink()'s own comment on why this list
    // is collected separately from the full relocation symbol table. Pre-link, exactly one of
    // `debugSourceFile` (this object's own file) or `debugFiles` (every input's file, once
    // `merge()` has combined them) is ever populated - never both.
    std::string debugSourceFile;
    std::vector<std::string> debugFiles;
    std::vector<ObjDebugLine> debugLines;
    std::vector<std::pair<std::string, bool>> debugSymbolNames;
};

}  // namespace rcc
