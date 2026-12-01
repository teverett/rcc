// EXPECT: 100
//
// The C67x floating-point instructions through asm { } (rcc's C has no float type on this
// target, so asm is the only way to reach them): single- and double-precision add, subtract,
// multiply, conversions to and from integers, compares and absolute value, each followed by
// its SPRU733A delay slots (3 for ADDSP/MPYSP/INTSP/SPINT/SPTRUNC/DPSP/DPINT/DPTRUNC, 4 for
// INTDP, 6 for ADDDP/SUBDP, 9 for MPYDP, 1 for SPDP/ABSDP/CMPxxDP).
int r[24];

int main() {
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        mvk .S1 7,a4
        mvk .S1 -3,a5
        intsp .L1 a4,a6
        intsp .L1 a5,a7
        nop 3
        addsp .L1 a6,a7,a8
        nop 3
        spint .L1 a8,a3
        nop 3
        stw .D1 a3,*+a10[0]
        mpysp .M1 a6,a7,a8
        nop 3
        spint .L1 a8,a3
        nop 3
        stw .D1 a3,*+a10[1]
        subsp .L1 a6,a7,a8
        nop 3
        sptrunc .L1 a8,a3
        nop 3
        stw .D1 a3,*+a10[2]
        mvkl .S1 0x40200000,a9
        mvkh .S1 0x40200000,a9
        spint .L1 a9,a3
        sptrunc .L1 a9,a11
        nop 3
        stw .D1 a3,*+a10[3]
        stw .D1 a11,*+a10[4]
        mvkl .S1 0x40600000,a9
        mvkh .S1 0x40600000,a9
        spint .L1 a9,a3
        nop 3
        stw .D1 a3,*+a10[5]
        abssp .S1 a7,a8
        mvkl .S1 0x40400000,a9
        mvkh .S1 0x40400000,a9
        cmpeqsp .S1 a8,a9,a3
        stw .D1 a3,*+a10[6]
        cmpgtsp .S1 a6,a7,a3
        stw .D1 a3,*+a10[7]
        cmpltsp .S1 a6,a7,a3
        stw .D1 a3,*+a10[8]
        spdp .S1 a6,a1:a0
        intdp .L1 a5,a13:a12
        nop 4
        adddp .L1 a1:a0,a13:a12,a15:a14
        nop 6
        dpint .L1 a15:a14,a3
        nop 3
        stw .D1 a3,*+a10[9]
        subdp .L1 a1:a0,a13:a12,a15:a14
        nop 6
        dptrunc .L1 a15:a14,a3
        nop 3
        stw .D1 a3,*+a10[10]
        mpydp .M1 a1:a0,a13:a12,a15:a14
        nop 9
        dpsp .L1 a15:a14,a8
        nop 3
        spint .L1 a8,a3
        nop 3
        stw .D1 a3,*+a10[11]
        absdp .S1 a13:a12,a15:a14
        nop 1
        dpint .L1 a15:a14,a3
        nop 3
        stw .D1 a3,*+a10[12]
        cmpgtdp .S1 a1:a0,a13:a12,a3
        nop 1
        stw .D1 a3,*+a10[13]
        cmpltdp .S1 a1:a0,a13:a12,a3
        nop 1
        stw .D1 a3,*+a10[14]
        cmpeqdp .S1 a1:a0,a1:a0,a3
        nop 1
        stw .D1 a3,*+a10[15]
        mvkl .S1 0x80000000,a9
        mvkh .S1 0x80000000,a9
        intspu .L1 a9,a3
        intdpu .L1 a9,a13:a12
        nop 4
        stw .D1 a3,*+a10[16]
        stw .D1 a13,*+a10[17]
        stw .D1 a12,*+a10[18]
        mvk .S2 9,b4
        intsp .L2X a4,b6
        intsp .L2 b4,b7
        nop 3
        addsp .L2X b7,a7,b8
        nop 3
        spint .L2 b8,b9
        nop 3
        stw .D1 b9,*+a10[19]
    }
    if (r[0] != 4) return 1;
    if (r[1] != -21) return 2;
    if (r[2] != 10) return 3;
    if (r[3] != 2) return 4;
    if (r[4] != 2) return 5;
    if (r[5] != 4) return 6;
    if (r[6] != 1) return 7;
    if (r[7] != 1) return 8;
    if (r[8] != 0) return 9;
    if (r[9] != 4) return 10;
    if (r[10] != 10) return 11;
    if (r[11] != -21) return 12;
    if (r[12] != 3) return 13;
    if (r[13] != 1) return 14;
    if (r[14] != 0) return 15;
    if (r[15] != 1) return 16;
    if (r[16] != 1325400064) return 17;
    if (r[17] != 1105199104) return 18;
    if (r[18] != 0) return 19;
    if (r[19] != 6) return 20;
    return 100;
}
