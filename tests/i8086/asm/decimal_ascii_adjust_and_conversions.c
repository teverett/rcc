// Decimal ascii adjust and conversions.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0x37 0x27 0x3F 0x2F 0xD4 0x0A 0xD5 0x0A 0x98 0x99
int main() {
#if defined(__8086__)
    asm {
        aaa
        daa
        aas
        das
        aam
        aad
        cbw
        cwd
    }
#endif
    return 0;
}
