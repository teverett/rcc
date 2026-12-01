// MCS-51 the reserved opcode 0xA5, reachable only as data.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0xA5
int main() {
#if defined(__MCS51__)
    asm {
        db 0xa5
    }
#endif
    return 0;
}
