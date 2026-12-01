// 8080 MVI r,data and MVI M,data, including negative and expression immediates.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x06 0x5A 0x0E 0x5A 0x16 0x5A 0x1E 0x5A 0x26 0x5A 0x2E 0x5A 0x36 0x5A 0x3E 0x5A 0x3E 0xFF 0x3E 0xFF 0x06 0x80 0x0E 0x11
// EXPECT_BYTES: 0x36 0x00
int main() {
#if defined(__8080__)
    asm {
        mvi b, 0x5a
        mvi c, 0x5a
        mvi d, 0x5a
        mvi e, 0x5a
        mvi h, 0x5a
        mvi l, 0x5a
        mvi m, 0x5a
        mvi a, 0x5a
        mvi a, 255
        mvi a, -1
        mvi b, -128
        mvi c, 0x10+2-1
        mvi m, 0
    }
#endif
    return 0;
}
