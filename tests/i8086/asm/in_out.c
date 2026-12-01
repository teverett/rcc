// In out.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0xE4 0x60 0xE5 0xFF 0xEC 0xED 0xE6 0x43 0xE7 0x40 0xEE 0xEF
int main() {
#if defined(__8086__)
    asm {
        in al, 0x60
        in ax, 0xff
        in al, dx
        in ax, dx
        out 0x43, al
        out 0x40, ax
        out dx, al
        out dx, ax
    }
#endif
    return 0;
}
