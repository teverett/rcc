// MCS-51 MOVC, MOVX through @DPTR and @Ri, PUSH/POP, XCH, XCHD.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/mcs51.txt).
// EXPECT_BYTES: 0x93 0x83 0xE0 0xE2 0xE3 0xF0 0xF2 0xF3 0xC0 0x45 0xD0 0x45 0xC5 0x45 0xC6 0xC7 0xC8 0xC9 0xCA 0xCB 0xCC 0xCD 0xCE 0xCF
// EXPECT_BYTES: 0xD6 0xD7
int main() {
#if defined(__MCS51__)
    asm {
        movc a, @a+dptr
        movc a, @a+pc
        movx a, @dptr
        movx a, @r0
        movx a, @r1
        movx @dptr, a
        movx @r0, a
        movx @r1, a
        push 0x45
        pop 0x45
        xch a, 0x45
        xch a, @r0
        xch a, @r1
        xch a, r0
        xch a, r1
        xch a, r2
        xch a, r3
        xch a, r4
        xch a, r5
        xch a, r6
        xch a, r7
        xchd a, @r0
        xchd a, @r1
    }
#endif
    return 0;
}
