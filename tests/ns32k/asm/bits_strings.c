// Bit, bit-field, array, string and block instructions from a C asm block: TBIT/SBIT/SBITI/
// CBIT/CBITI/IBIT, FFS, EXT/INS with a register offset, EXTS/INSS with an implied offset and
// length byte, CVTP, CHECK, INDEX, MOVS/CMPS/SKPS with their translate (T) forms and b/w/u
// options, MOVM/CMPM block lengths in bytes, and MOVSU/MOVUS.
// EXPECT_BYTES: 74 0b 04
// EXPECT_BYTES: 2e b3 08 08
// EXPECT_BYTES: ce 8b 08 ab
// EXPECT_BYTES: ee b1 68 04
// EXPECT_BYTES: ce 41 6b 04 04 02
// EXPECT_BYTES: 0e 80 07
// EXPECT_BYTES: ae 4c 6b 04 04
int main() {
#if defined(__NS32K__)
    asm {
        br skip
        tbitb r1, 4(r5)
        sbitd r1, 4(r5)
        sbitiw $3, r2
        cbitb r1, r2
        cbitid $31, 0(r0)
        ibitw $2, r3
        ffsd r1, r2
        extd r6, r1, r2, 8
        insw r3, $7, 0(r1), 16
        inssd r1, r2, 5, 12
        extsb 0(r1), r2, 0, 8
        cvtp r6, 4(r5), r2
        checkw r6, 4(r5), r2
        indexb r6, r1, r2
        movsb
        movsw b
        movsd w
        cmpsb u
        skpsb b,u
        movst b,u
        cmpst
        skpst w
        movmw 4(r5), 4(r5), 4
        cmpmd 0(r0), 0(r1), 16
        movsub 4(r5), 4(r5)
        movusd 0(r0), 0(r1)
    skip:
    }
#endif
    return 0;
}
