#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=a2boot` (link-output only): a self-booting Apple ][ 5.25" disk image with NO DOS
// 3.3/ProDOS filesystem involved - track 0, sector 0 holds hand-generated 6502 machine code
// (Apple2BootSector.h, in src/bootloader/apple2/) that replays the Disk II controller's own GCR
// nibble protocol by hand to read the rest of the program directly off the raw disk, then jumps
// to it. Unlike Dos33Format/ProDosFormat (a file inside an existing filesystem another program
// has to load), this image runs itself from a cold boot/`PR#6` - there is no file, catalogue or
// directory of any kind on it.
//
// Container convention: `tracks(35) * sectors(16) * 256` = 143,360 bytes total. The boot sector's
// own 6502 code (Apple2BootSector.cpp) never applies an interleave/skew table itself - it always
// stores a sector at `obj.base + (addressField'sOwnSectorNumber - 1) * 256`, treating the
// physical sector number the disk hardware reports as already being the right destination index.
// That's only correct if whatever encodes this file onto a real or emulated track also places
// physical sector N's data at this file's own byte offset N*256 - true of real DOS 3.3/ProDOS
// hardware-RWTS-free raw writes, but NOT of MAME's own `a2_16sect_format::load()` (confirmed this
// session, reading its source directly): it applies the real, historical DOS 3.3 "skew" table
// (`dos_skewing[]` in that same file) when turning this flat file into GCR, writing physical
// sector N's data field from this file's own sector `dos_skewing[N]`, not sector N - for read
// *speed* on real 5.25" hardware (letting software catch up between logically-adjacent sectors
// without waiting a full revolution), nothing to do with correctness, but still something this
// writer has to counteract since nothing on the boot-sector side does. kSkewTable below is that
// same table; write()/read() each apply it once, in opposite directions, so that physical sector
// N - wherever it actually lands once a GCR-aware reader like MAME encodes this file - ends up
// holding file sector N's own bytes, keeping the boot sector's own skew-free assumption true.
//
// v1 scope: the program loads from track 0 only - physical sectors 1-15 (track 0's sector 0 is
// the boot sector itself), i.e. at most 15*256 = 3,840 bytes. `write()` rejects a bigger program
// outright rather than silently truncating it or spilling onto track 1 (stepper-phase
// track-seeking is a second, separately-timing-sensitive boot routine, out of scope for v1 - see
// Apple2BootSector.h's own header comment). Sectors past what the program needs, and every track
// past track 0, stay zero-filled; the image is still a full 35-track image so it mounts normally
// everywhere.
//
// `read()` can't invert `write()`: the boot sector's own 6502 code is where `obj.base` and the
// real program length actually live (baked into literal operands), not in any header field this
// reader could parse back out, and a zero-padded last sector loses the real length outright. See
// Apple2BootDiskReader::read()'s own comment for the lossy, diagnostic-only behavior this uses
// instead - tests exercise the writer's own byte layout, not a round trip (same reasoning as
// list/ListFormat.h's `read()`, which refuses entirely; this one still returns something, since
// there's a well-defined "every byte track 0 sector 1 onward held" to hand back).
class Apple2BootDiskWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

class Apple2BootDiskReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
