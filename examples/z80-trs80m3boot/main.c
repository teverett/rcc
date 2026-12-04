// A minimal "hello world" that boots directly off the trs80m3boot disk image with no
// TRSDOS/LDOS/NEWDOS filesystem and no src/rt/trs80/ runtime library linked in (that library's
// whole object is bigger than the boot sector's 2,048-byte track-0-only budget - see
// src/fileformat/trs80boot/Trs80BootDisk.h). Writes straight into video RAM ($3C00-$3FFF), the
// same hardware src/rt/trs80/trs80.c's own trs80_puts() writes to - no ROM call either way, so
// this is the exact same video-RAM access that library makes, just inlined here to stay inside
// the tiny budget.
int main() {
    char *msg = "HELLO, WORLD!";
    unsigned char *video = (unsigned char *)15360;  // $3C00, TRS80_VIDEO_BASE
    int i = 0;
    while (msg[i] != 0) {
        video[i] = msg[i];
        i = i + 1;
    }
    return 0;
}
