// Interrupts.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0xCD 0x21 0xCD 0x03 0xCC 0xCE 0xCF
int main() {
#if defined(__8086__)
    asm {
        int 0x21
        int 3
        int3
        into
        iret
    }
#endif
    return 0;
}
