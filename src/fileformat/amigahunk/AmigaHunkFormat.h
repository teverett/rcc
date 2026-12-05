#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=hunk` (link-output only, same group as Raw/Rim/Ptr/A7out/List/Dos33/ProDos/Cmd/
// ColecoRom/Decb/Prg - see FileFormat.h): AmigaOS's own executable load-file format, the byte
// layout `LoadSeg()` (and every Amiga emulator) reads directly off disk.
//
// This writer always emits exactly one HUNK_CODE hunk, holding the linked program's whole
// `textBytes` (code, data and bss already combined into one stream by M68kCodegen's own `org 0`
// convention - see M68kCodegen.cpp), followed by one HUNK_RELOC32 block (if `obj.relocatedOffsets`
// is non-empty) and HUNK_END:
//
//   HUNK_HEADER (0x3F3), no resident-library names, one hunk, hunk size in longwords
//   HUNK_CODE   (0x3E9), size in longwords, the code bytes (padded to a 4-byte boundary)
//   HUNK_RELOC32 (0x3EC), one (count, hunk=0, offsets...) run, 0 count to terminate - only when
//                 there's at least one relocation; omitted entirely otherwise
//   HUNK_END    (0x3F2)
//
// AmigaOS loads a hunk wherever free memory allows, not at a fixed address, so every absolute
// 32-bit reference this program's own code or data embeds (every `jsr <label>`, every `dc.l
// <label>`, every `move.l #<label>,...`) must be listed as a HUNK_RELOC32 offset: LoadSeg() adds
// the hunk's real runtime base to each one once it knows it (see AmigaLinkerFactory.cpp's own
// comment, and ObjectFile::relocatedOffsets). The entry point is this single hunk's first byte
// (`_start`, AmigaLinkerFactory.cpp's own entry object): AmigaDOS enters a CLI program with a JSR
// there and treats the D0 left behind by the matching RTS as the program's own DOS return code.
class AmigaHunkFormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

class AmigaHunkFormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
