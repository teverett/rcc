// PIC18 relative branches: BC, BNC, BZ, BNZ, BOV, BNOV, BN, BNN (8-bit offset) and BRA, RCALL
// (11-bit offset), each taken and not taken, on flags set directly and by arithmetic. The skipped
// block checks the offset encoding forward and backward against Table 31-1's n field (EXPECT_WORDS);
// the rest runs on gpsim, and each check in main() contributes one result bit.
// EXPECT_WORDS: 0xE2FF 0xE6FE 0xE305 0xE7FC 0xE503 0xE102 0xE401 0xE000 0xD7F7 0xDFFE 0xD001 0xD800
// EXPECT: 15
unsigned char v0, v1, v2, v3;
int main() {
#if defined(__PIC18__)
    asm {
        goto skip
r0:
        bc r0
        bn r0
        bnc r1
        bnn r0
        bnov r1
        bnz r1
        bov r1
        bz r1
r1:
        bra r0
        rcall r1
        bra r2
        rcall r2
r2:
skip:
        clrf g_v0
        clrf g_v1
        clrf g_v2
        clrf g_v3
        bsf STATUS, 0
        bc t0
        bra n0
t0:
        bsf g_v0, 0
n0:
        bcf STATUS, 0
        bc m0
        bsf g_v1, 0
m0:
        bcf STATUS, 0
        bnc t1
        bra n1
t1:
        bsf g_v0, 1
n1:
        bsf STATUS, 0
        bnc m1
        bsf g_v1, 1
m1:
        bsf STATUS, 2
        bz t2
        bra n2
t2:
        bsf g_v0, 2
n2:
        bcf STATUS, 2
        bz m2
        bsf g_v1, 2
m2:
        bcf STATUS, 2
        bnz t3
        bra n3
t3:
        bsf g_v0, 3
n3:
        bsf STATUS, 2
        bnz m3
        bsf g_v1, 3
m3:
        bsf STATUS, 3
        bov t4
        bra n4
t4:
        bsf g_v0, 4
n4:
        bcf STATUS, 3
        bov m4
        bsf g_v1, 4
m4:
        bcf STATUS, 3
        bnov t5
        bra n5
t5:
        bsf g_v0, 5
n5:
        bsf STATUS, 3
        bnov m5
        bsf g_v1, 5
m5:
        bsf STATUS, 4
        bn t6
        bra n6
t6:
        bsf g_v0, 6
n6:
        bcf STATUS, 4
        bn m6
        bsf g_v1, 6
m6:
        bcf STATUS, 4
        bnn t7
        bra n7
t7:
        bsf g_v0, 7
n7:
        bsf STATUS, 4
        bnn m7
        bsf g_v1, 7
m7:
        movlw 0x7F
        addlw 1
        bnov a0
        bsf g_v2, 0
a0:
        bnn a1
        bsf g_v2, 1
a1:
        rcall sub
        rcall sub
        bra done
sub:
        incf g_v3, f
        return
done:
    }
#endif
    return (v0 == 0xFF) + (v1 == 0xFF) * 2 + (v2 == 3) * 4 + (v3 == 2) * 8;
}
