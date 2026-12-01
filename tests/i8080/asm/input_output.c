// 8080 IN and OUT on ports 0, 0x10 and 0xff.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0xDB 0x00 0xD3 0x00 0xDB 0x10 0xD3 0x10 0xDB 0xFF 0xD3 0xFF
int main() {
#if defined(__8080__)
    asm {
        in 0
        out 0
        in 16
        out 16
        in 255
        out 255
    }
#endif
    return 0;
}
