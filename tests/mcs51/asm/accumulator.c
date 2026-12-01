// MCS-51 CLR/CPL/RL/RLC/RR/RRC/SWAP A.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0xE4 0xF4 0x23 0x33 0x03 0x13 0xC4
int main() {
#if defined(__MCS51__)
    asm {
        clr a
        cpl a
        rl a
        rlc a
        rr a
        rrc a
        swap a
    }
#endif
    return 0;
}
