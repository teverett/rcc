// EXPECT: 100
//
// .L unit integer instructions through asm { }, on both register files and through the cross
// path, run on tests/tms320c6713_sim.py. Results go to r[] through an A-side pointer.
int r[24];

int main() {
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        mvk .S1 7,a4
        mvk .S2 -5,b5
        add .L1 a4,a4,a3
        stw .D1 a3,*+a10[0]
        add .L1X a4,b5,a3
        stw .D1 a3,*+a10[1]
        add .L2 -16,b5,b3
        stw .D1 b3,*+a10[2]
        sub .L2X b5,a4,b3
        stw .D1 b3,*+a10[3]
        sub .L1 a4,-15,a3
        stw .D1 a3,*+a10[4]
        and .L1 15,a4,a3
        or .L2X -16,a4,b3
        stw .D1 a3,*+a10[5]
        stw .D1 b3,*+a10[6]
        xor .L1X a4,b5,a3
        stw .D1 a3,*+a10[7]
        abs .L2 b5,b3
        stw .D1 b3,*+a10[8]
        neg .L1 a4,a3
        stw .D1 a3,*+a10[9]
        not .L2 b5,b3
        stw .D1 b3,*+a10[10]
        mv .L1X b5,a3
        stw .D1 a3,*+a10[11]
        zero .L1 a3
        stw .D1 a3,*+a10[12]
        cmpgt .L1X a4,b5,a3
        stw .D1 a3,*+a10[13]
        cmpltu .L2X b5,a4,b3
        stw .D1 b3,*+a10[14]
        cmpeq .L1 7,a4,a3
        stw .D1 a3,*+a10[15]
        mvkl .S1 0x7FFFFFFF,a6
        mvkh .S1 0x7FFFFFFF,a6
        sadd .L1 a6,a4,a3
        stw .D1 a3,*+a10[16]
        mvk .S1 0x1000,a7
        lmbd .L1 1,a7,a3
        stw .D1 a3,*+a10[17]
        norm .L1 a7,a3
        stw .D1 a3,*+a10[18]
        mvk .S1 100,a8
        mvk .S1 30,a9
        subc .L1 a8,a9,a3
        stw .D1 a3,*+a10[19]
        add .L1 a6,a6,a1:a0
        sat .L1 a1:a0,a3
        stw .D1 a3,*+a10[20]
        stw .D1 a1,*+a10[21]
        addu .L1 a6,a6,a1:a0
        stw .D1 a0,*+a10[22]
        ssub .L2X b5,a6,b3
        stw .D1 b3,*+a10[23]
    }
    if (r[0] != 14) return 1;
    if (r[1] != 2) return 2;
    if (r[2] != -21) return 3;
    if (r[3] != -12) return 4;
    if (r[4] != 22) return 5;
    if (r[5] != 7) return 6;
    if (r[6] != -9) return 7;
    if (r[7] != -4) return 8;
    if (r[8] != 5) return 9;
    if (r[9] != -7) return 10;
    if (r[10] != 4) return 11;
    if (r[11] != -5) return 12;
    if (r[12] != 0) return 13;
    if (r[13] != 1) return 14;
    if (r[14] != 0) return 15;
    if (r[15] != 1) return 16;
    if (r[16] != 2147483647) return 17;
    if (r[17] != 19) return 18;
    if (r[18] != 18) return 19;
    if (r[19] != 141) return 20;
    if (r[20] != 2147483647) return 21;
    if (r[21] != 0) return 22;
    if (r[22] != -2) return 23;
    if (r[23] != -2147483647 - 1) return 24;
    return 100;
}
