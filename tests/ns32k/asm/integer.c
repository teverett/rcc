// Integer instructions from a C asm block: format 4 (MOV/ADD/ADDC/SUB/SUBC/AND/OR/BIC/XOR/CMP),
// format 2's quick forms (MOVQ/ADDQ/CMPQ/Scond), format 6 (ABS/NEG/COM/NOT/ASH/LSH/ROT and the
// packed-decimal ADDP/SUBP) and format 7 (MUL/QUO/REM/DIV/MOD, MEI/DEI on a register pair and
// the MOVX/MOVZ extensions), in byte, word and double-word sizes, acting on globals.
// EXPECT_BYTES: 97 08
// EXPECT_BYTES: 97 a0 12 34 56 78
// EXPECT_BYTES: 8f 0e
// EXPECT_BYTES: 3c 08
// EXPECT_BYTES: 4e b3 08
// EXPECT_BYTES: ce a7 08
// EXPECT_BYTES: ce af 08
// EXPECT_BYTES: ce 98 08
int a;
int b;
short h;
char c;
int main() {
#if defined(__NS32K__)
    asm {
        movd r1, r2
        movd $0x12345678, r2
        addqd -3, r1
        seqb r1
        absd r1, r2
        meid r1, r2
        deid r1, r2
        movzbd r1, r2
        movd @g_a, r0
        addd $5, r0
        addcd $0, r0
        subd @g_b, r0
        subcw $1, @g_h
        andd $0xFF, r0
        orw $0x100, r0
        bicb $1, r0
        xord r0, r0
        cmpd r0, @g_a
        movqw 7, @g_h
        cmpqb -1, @g_c
        sltd r3
        shiw @g_h
        negd r0, r1
        comw r1, r2
        notb r2, r3
        ashd $-2, r3
        lshw $4, r3
        rotb $1, r3
        addpb $0x19, r3
        subpd r1, r3
        mulw $3, r3
        quod $7, r3
        remd $7, r3
        divb $2, r3
        modw $5, r3
        meiw r1, r2
        deib r1, r2
        movxbw r1, r2
        movzbw r1, r2
        movxwd r1, r2
        movzwd r1, r2
        movxbd @g_c, r4
    }
#endif
    return 0;
}
