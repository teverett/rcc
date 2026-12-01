// EXPECT: 100
//
// .D unit arithmetic (ADD/SUB, the ADDA/SUBA address scalings, MV, ZERO) and every .M unit
// integer multiply, each followed by its delay slots (1 for 16x16, 8 for MPYI, 9 for MPYID).
int r[28];

int main() {
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        mvk .S1 100,a4
        mvk .S1 3,a5
        add .D1 a4,a5,a3
        stw .D1 a3,*+a10[0]
        sub .D1 a4,31,a3
        stw .D1 a3,*+a10[1]
        addab .D1 a4,a5,a3
        stw .D1 a3,*+a10[2]
        addah .D1 a4,a5,a3
        stw .D1 a3,*+a10[3]
        addaw .D1 a4,a5,a3
        stw .D1 a3,*+a10[4]
        addad .D1 a4,a5,a3
        stw .D1 a3,*+a10[5]
        subab .D1 a4,7,a3
        stw .D1 a3,*+a10[6]
        subah .D1 a4,7,a3
        stw .D1 a3,*+a10[7]
        subaw .D1 a4,a5,a3
        stw .D1 a3,*+a10[8]
        mv .D2 b13,b3
        stw .D1 b3,*+a10[9]
        zero .D1 a3
        stw .D1 a3,*+a10[10]
        mvkl .S1 0xFFFE0003,a6
        mvkh .S1 0xFFFE0003,a6
        mvkl .S2 0x0004FFFB,b6
        mvkh .S2 0x0004FFFB,b6
        mpy .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[11]
        mpyu .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[12]
        mpyus .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[13]
        mpysu .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[14]
        mpyh .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[15]
        mpyhu .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[16]
        mpyhl .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[17]
        mpylh .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[18]
        mpyhslu .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[19]
        mpyluhs .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[20]
        mpy .M1 -3,a5,a3
        nop 1
        stw .D1 a3,*+a10[21]
        smpy .M1X a6,b6,a3
        nop 1
        stw .D1 a3,*+a10[22]
        mvkl .S1 0x8000,a7
        smpy .M1 a7,a7,a3
        nop 1
        stw .D1 a3,*+a10[23]
        mvkl .S1 -100000,a8
        mvkh .S1 -100000,a8
        mvkl .S1 30000,a9
        mvkh .S1 30000,a9
        mpyi .M1 a8,a9,a3
        nop 8
        stw .D1 a3,*+a10[24]
        mpyid .M1 a8,a9,a1:a0
        nop 9
        stw .D1 a0,*+a10[25]
        stw .D1 a1,*+a10[26]
        mpyi .M1 -2,a9,a3
        nop 8
        stw .D1 a3,*+a10[27]
    }
    if (r[0] != 103) return 1;
    if (r[1] != 69) return 2;
    if (r[2] != 103) return 3;
    if (r[3] != 106) return 4;
    if (r[4] != 112) return 5;
    if (r[5] != 124) return 6;
    if (r[6] != 93) return 7;
    if (r[7] != 86) return 8;
    if (r[8] != 88) return 9;
    if (r[9] != 0) return 10;
    if (r[10] != 0) return 11;
    if (r[11] != -15) return 12;
    if (r[12] != 3 * 65531) return 13;
    if (r[13] != 3 * -5) return 14;
    if (r[14] != 3 * 65531) return 15;
    if (r[15] != -8) return 16;
    if (r[16] != 65534 * 4) return 17;
    if (r[17] != -2 * -5) return 18;
    if (r[18] != 12) return 19;
    if (r[19] != -2 * 65531) return 20;
    if (r[20] != 3 * 4) return 21;
    if (r[21] != -9) return 22;
    if (r[22] != -30) return 23;
    if (r[23] != 2147483647) return 24;
    if (r[24] != 1294967296) return 25;
    if (r[25] != 1294967296) return 26;
    if (r[26] != -1) return 27;
    if (r[27] != -60000) return 28;
    return 100;
}
