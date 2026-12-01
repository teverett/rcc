// Rcc dialect.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0x01 0xFF 0xFF 0x34 0x12 0xFE 0xFF 0x90 0x90 0x90 0x8A 0x47 0x02 0x88 0x46 0xFC 0xFF 0x1E 0x34 0x12
int main() {
#if defined(__8086__)
    asm {
        db 1, 0xff, -1
        dw 0x1234, -2
        times (3) db 0x90
        movb ax, [bx+2]
        movb [bp-4], ax
        callf [0x1234]
    }
#endif
    return 0;
}
