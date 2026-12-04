#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=trs80m1boot`/`trs80m3boot` (link-output only, `--target=z80`): a self-booting TRS-80
// floppy disk image with no TRSDOS/LDOS/NEWDOS filesystem of any kind - track 0 holds the boot
// sector (Trs80BootSector.h, in src/bootloader/trs80/), which the real ROM loads and jumps to on
// its own (track 0, sector 0 on a Model I; track 0, sector 1 on a Model III - see
// Trs80BootSector.cpp's own header comment for why), and which then reads the rest of the
// program directly off the disk via the floppy disk controller and jumps into it.
//
// Container: single-sided, single-density, 35 tracks * 10 sectors/track * 256 bytes = 89,600
// bytes - the standard TRS-80 geometry both models' ROM already assumes for its own
// track-0/sector-0-or-1 boot read. v1 scope: the program loads from track 0 only - sectors 1-9
// on a Model I disk (2,304 bytes), sectors 2-9 on a Model III disk (2,048 bytes; sector 0 is left
// unused rather than reused, to keep the boot sector's own read loop a plain, monotonic
// increment - see Trs80BootSector.cpp). `write()` rejects a bigger program outright rather than
// silently truncating it or stepping onto another track (track-stepping is a second, separately
// unverified routine, out of scope for v1 - the same reasoning `PcBiosBootDisk.h`'s own "v1
// scope" comment gives for that format's own cylinder-0/head-0-only limit). Sectors past what
// the program needs stay zero-filled; the image is still a full 89,600-byte image either way.
//
// `read()` can't invert `write()`: `obj.base` is baked into the boot sector's own machine code
// (the load-destination and final-jump immediates), not recoverable from any header field this
// reader could parse back out - same lossy, diagnostic-only behavior as `PcBiosBootDiskReader`'s
// own (see its own comment).
class Trs80BootDiskWriter : public FileFormatWriter {
   public:
    explicit Trs80BootDiskWriter(bool isModel3) : isModel3_(isModel3) {}
    std::string write(const ObjectFile &obj) const override;

   private:
    bool isModel3_;
};

class Trs80BootDiskReader : public FileFormatReader {
   public:
    explicit Trs80BootDiskReader(bool isModel3) : isModel3_(isModel3) {}
    ObjectFile read(const std::string &bytes) const override;

   private:
    bool isModel3_;
};

}  // namespace rcc
