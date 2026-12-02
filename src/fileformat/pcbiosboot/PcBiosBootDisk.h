#pragma once

#include "fileformat/FileFormat.h"

namespace rcc {

// `--format=img` (link-output only): a self-booting PC floppy disk image with no filesystem of
// any kind - track 0, head 0, sector 1 holds the boot sector (PcBiosBootSector.h, in
// src/bootloader/i386pcbios/), which loads the rest of the program directly off the disk via
// INT 13h, switches to 32-bit protected mode, and jumps into it. There is no BIOS loader
// convention involved beyond raw INT 13h sector reads (no Multiboot, no DOS) - this image boots
// a real PC (or qemu-system-i386/Bochs/VirtualBox) from a cold reset through real BIOS POST.
//
// Container: a standard 1.44MB 3.5" floppy layout, 80 cylinders * 2 heads * 18 sectors/track *
// 512 bytes = 1,474,560 bytes, so QEMU and real BIOSes auto-detect its geometry from the image
// size alone. v1 scope: the program loads from cylinder 0, head 0 only - physical sectors 2-18
// (sector 1 is the boot sector itself), i.e. at most 17*512 = 8,704 bytes. `write()` rejects a
// bigger program outright rather than silently truncating it or spilling onto another
// track/head (track-stepping/head-switching is a second, separately-timing-sensitive boot
// routine, out of scope for v1). Sectors past what the program needs stay zero-filled; the
// image is still a full 1.44MB image so it mounts/boots normally everywhere.
//
// `read()` can't invert `write()`: `obj.base` is baked into the boot sector's own machine code
// (the INT 13h destination buffer offset and the final far jump's offset), not recoverable from
// any header field this reader could parse back out. See PcBiosBootDiskReader::read()'s own
// comment for the lossy, diagnostic-only behavior this uses instead.
class PcBiosBootDiskWriter : public FileFormatWriter {
   public:
    std::string write(const ObjectFile &obj) const override;
};

class PcBiosBootDiskReader : public FileFormatReader {
   public:
    ObjectFile read(const std::string &bytes) const override;
};

}  // namespace rcc
