// Z80 Directives (rcc dialect).
// Every form of the group through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/z80.txt).
// EXPECT_BYTES: 0x01 0x02 0xFF 0xFF 0x34 0x12 0xFF 0xFF
int main() {
#if defined(__Z80__)
    asm {
        db 1, 2, 255, -1
        dw 0x1234, -1
    }
#endif
    return 0;
}
