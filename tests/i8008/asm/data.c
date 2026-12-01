// Data directives inside an asm block.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8008.txt).
// EXPECT_BYTES: 0x01 0xFF 0xFF 0x34 0x12 0xFF 0xFF
int main() {
#if defined(__8008__)
    asm {
        db 1, 255, -1
        dw 0x1234, -1
    }
#endif
    return 0;
}
