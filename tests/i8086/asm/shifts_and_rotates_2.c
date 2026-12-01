// Shifts and rotates.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0xD0 0x2F 0xD3 0x6E 0x04 0xD0 0xF8 0xD1 0xFB 0xD2 0xFE 0xD3 0xFE 0xD0 0x3F 0xD3 0x7E 0x04
int main() {
#if defined(__8086__)
    asm {
        shr byte [bx], 1
        shr word [bp+4], cl
        sar al, 1
        sar bx, 1
        sar dh, cl
        sar si, cl
        sar byte [bx], 1
        sar word [bp+4], cl
    }
#endif
    return 0;
}
