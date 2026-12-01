// 8080 db and dw data directives.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x01 0x02 0xFF 0xFF 0x80 0x34 0x12 0xFF 0xFF
int main() {
#if defined(__8080__)
    asm {
        db 1, 2, 255
        db -1, -128
        dw 0x1234, -1
    }
#endif
    return 0;
}
