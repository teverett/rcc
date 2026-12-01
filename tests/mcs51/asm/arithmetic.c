// MCS-51 ADD/ADDC/SUBB A,<src> in every addressing mode.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0x24 0x5A 0x25 0x45 0x26 0x27 0x28 0x29 0x2A 0x2B 0x2C 0x2D 0x2E 0x2F 0x34 0x5A 0x35 0x45 0x36 0x37 0x38 0x39 0x3A 0x3B
// EXPECT_BYTES: 0x3C 0x3D 0x3E 0x3F 0x94 0x5A 0x95 0x45 0x96 0x97 0x98 0x99 0x9A 0x9B 0x9C 0x9D 0x9E 0x9F
int main() {
#if defined(__MCS51__)
    asm {
        add a, #0x5a
        add a, 0x45
        add a, @r0
        add a, @r1
        add a, r0
        add a, r1
        add a, r2
        add a, r3
        add a, r4
        add a, r5
        add a, r6
        add a, r7
        addc a, #0x5a
        addc a, 0x45
        addc a, @r0
        addc a, @r1
        addc a, r0
        addc a, r1
        addc a, r2
        addc a, r3
        addc a, r4
        addc a, r5
        addc a, r6
        addc a, r7
        subb a, #0x5a
        subb a, 0x45
        subb a, @r0
        subb a, @r1
        subb a, r0
        subb a, r1
        subb a, r2
        subb a, r3
        subb a, r4
        subb a, r5
        subb a, r6
        subb a, r7
    }
#endif
    return 0;
}
