#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=ace` (link-output only, same group as Raw/Rim/Ptr/A7out/List/Dos33/ProDos/Cmd/
// ColecoRom/Decb/Prg/.../IntelHex - see FileFormat.h): the Jupiter Ace's own cassette "bytes
// file" layout, the same two-chunk shape every Ace emulator's `.tap`/`.ace` file uses (ACE32,
// VACE, xAce - see jupiter-ace.co.uk's own "Ace Tape Format"/"TAP file format" pages, and
// k1.spdns.de's zxsp emulator source for the checksum, both cited below) - a sequence of
// 2-byte-little-endian-length-prefixed chunks, one chunk per block, with no outer file header of
// its own. This writer always emits exactly two chunks (one program per `ObjectFile`, the same
// "one transfer per file" shape `CmdFormat`/`PrgFormat` use): a 25-byte header block plus its own
// checksum byte, then the program's own bytes plus their own checksum byte. A real Ace tape can
// concatenate several header/data pairs back to back (per jupiter-ace.co.uk's own FAQ), but
// nothing here ever has more than one `ObjectFile` to write.
//
// Header block (25 bytes, jupiter-ace.co.uk's own "Ace Tape Format" page):
//   offset  0      file type (1 byte) - 0 means a FORTH dictionary save; any non-zero value
//                  means a plain bytes file (the page's own wording: "For a bytes file, any
//                  non-zero value may be used"). This writer always uses 0xFF.
//   offset  1-10   filename (10 bytes, space-padded/truncated) - `ObjectFile` carries no
//                  filename of its own, so this writer always emits "RCC" padded with spaces.
//   offset 11-12   file length, 16-bit little-endian (the program's own byte count)
//   offset 13-14   start address, 16-bit little-endian (`obj.base` - where the data block loads)
//   offset 15-24   five sysvar fields (current word, CURRENT, CONTEXT, VOCLNK, STKBOT), each
//                  16-bit, unused for a bytes file - the page says unused fields "are filled with
//                  spaces", so this writer fills all ten bytes with 0x20.
//   offset 25      checksum: every one of the 25 bytes above, XORed together. k1.spdns.de's own
//                  zxsp emulator source documents the Ace's checksum as covering the type byte
//                  too ("[filetype .. STKBOT] XORed together (unlike Spectrum WITHOUT
//                  Blocktype)"), unlike the Spectrum's own convention of excluding its leading
//                  flag byte - this is why this header's checksum is a plain XOR of the full
//                  25-byte block with no byte excluded.
//
// Data block: the program's own bytes, then one checksum byte - the same plain XOR-of-every-byte
// computation as the header's own, over the data bytes only.
//
// Not attempted: a FORTH dictionary save (type byte 0, encoding the interpreter's own live
// vocabulary/stack state) - this project's own runtime libraries never touch the FORTH
// interpreter at all (see src/rt/ace/ace.h's own header comment), so there is no dictionary state
// to serialize; every file this writer produces is a type-0xFF bytes file.
class AceFormatWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

// Reads back only what this writer produces: exactly one header chunk (26 bytes: the 25-byte
// header plus its own checksum) followed by exactly one data chunk (the header's own declared
// file length, plus its own checksum). Rejects a truncated file, a header chunk of the wrong
// length, a checksum mismatch in either block, and a data chunk whose length doesn't match the
// header's own file-length field.
class AceFormatReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
