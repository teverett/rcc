// A minimal "hello world" that boots directly off the a2boot disk image with no DOS 3.3/ProDOS
// filesystem and no src/rt/apple2/ runtime library linked in (that library's whole object would
// blow past the boot sector's 3,840-byte track-0-only budget - see
// src/fileformat/apple2boot/Apple2BootDisk.h). Prints through the Apple ][ Monitor ROM's COUT
// ($FDED), which is firmware baked into every real/emulated Apple ][ regardless of how (or
// whether) a disk was ever booted - the same call src/rt/apple2/apple2.c's own a2_cout() makes.
unsigned char rt_a;

void putch(unsigned char c) {
    rt_a = c | 128;  // COUT treats bit 7 clear as inverse/flashing text or a control code
    asm {
        lda g_rt_a
        jsr 65005  ; COUT, $FDED
    }
}

int main() {
    char *msg = "HELLO, WORLD!";
    int i = 0;
    while (msg[i] != 0) {
        putch(msg[i]);
        i = i + 1;
    }
    asm {
        jsr 64910  ; CROUT, $FD8E
    }
    return 0;
}
