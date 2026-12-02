#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=hex` (link-output only, same group as Raw/Rim/Ptr/A7out/List/Dos33/ProDos/Cmd/
// ColecoRom/Decb/Prg - see FileFormat.h): standard Intel HEX ASCII records, the format the
// PIC16/PIC18 codegens already write for a single compiled file (see PIC16Assembler.cpp's own
// `toIntelHex()`) and the format the Intellec 8/MOD 80 monitor's own tape `W`/`R` commands punch
// and read. Unlike that per-codegen helper, this is the `--link`-level FileFormatKind every
// other target's own GenericLinker reaches the same way it reaches `raw`/`coff`/`elf`/`aout`.
//
// `obj.base` (16-bit) is the load address of `obj.textBytes[0]`; the writer emits one type-00
// data record per 16 bytes of `textBytes`, each record's checksum the two's-complement of the
// sum of every byte from its own byte count through its own data (not including the leading
// ':' or the checksum byte itself), then a type-01 EOF record (`:00000001FF`, no data, address
// 0000 - the EOF record carries no load-address or entry-point meaning in the standard this
// follows, unlike some vendor-specific dialects of the format).
class IntelHexFormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

// Reads back only what this writer produces: type-00 records assumed contiguous from the first
// record's own address (`obj.base`), terminated by a type-01 EOF record. Rejects a malformed
// line (bad leading ':', bad hex digits, a checksum that doesn't match, or a record shorter than
// its own declared byte count) and an input with no EOF record at all.
class IntelHexFormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
