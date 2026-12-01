// dw, dh and db data (numbers, negative numbers, a label address, an equate) laid out inside
// an asm block and read back with ld/ldh/ldb. Each check in main() contributes one result bit.
// EXPECT_BYTES: 23 00 01 00 00 00 00 23 02 01 01 00 00 00 05 00 00 02
// EXPECT: 127
int r0, r1, r2, r3, r4, r5, r6;
int main() {
#if defined(__SATURN__)
    asm {
        goto past
k_limit = 0x40 + 2
tbl:
        dw 0xDEADBEEF, -2, tbl
        dh 0xBEEF, -1
        db 200, -1, k_limit
past:
        ld a, [tbl]
        st [G_r0], a
        ld a, [tbl+4]
        st [G_r1], a
        ld a, [tbl+8]
        mov c, tbl
        sub a, c
        st [G_r2], a
        ldh a, [tbl+12]
        st [G_r3], a
        ldh a, [tbl+14]
        st [G_r4], a
        mov c, tbl+16
        ldb a, [c]
        ldb b, [c+1]
        add a, b
        st [G_r5], a
        ldb a, [c+2]
        st [G_r6], a
    }
#endif
    return (r0 == (int)0xDEADBEEF) + (r1 == -2) * 2 + (r2 == 0) * 4 + (r3 == 0xBEEF) * 8 + (r4 == 0xFFFF) * 16 +
           (r5 == 455) * 32 + (r6 == 66) * 64;
}
