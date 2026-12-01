// 8080 LDAX/STAX through BC and DE, and XCHG.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0x0A 0x02 0x1A 0x12 0xEB
int main() {
#if defined(__8080__)
    asm {
        ldax b
        stax b
        ldax d
        stax d
        xchg
    }
#endif
    return 0;
}
