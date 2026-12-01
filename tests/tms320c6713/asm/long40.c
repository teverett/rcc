// EXPECT: 100
//
// The 40-bit long forms (odd:even register pairs, upper 24 bits of the odd register
// zero-filled on write and ignored on read): ADD/SUB/ADDU/SUBU into a long, long + int, SADD
// and SSUB saturating at 40 bits, ABS/NEG/MV/NORM/SAT on a long, the long compares and the
// long shifts.
int r[24];

int main() {
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        mvkl .S1 0x7FFFFFFF,a4
        mvkh .S1 0x7FFFFFFF,a4
        mvk .S1 -1,a5
        add .L1 a4,a4,a1:a0
        stw .D1 a0,*+a10[0]
        stw .D1 a1,*+a10[1]
        add .L1 a5,a1:a0,a3:a2
        stw .D1 a2,*+a10[2]
        stw .D1 a3,*+a10[3]
        sub .L1 a5,a4,a1:a0
        stw .D1 a0,*+a10[4]
        stw .D1 a1,*+a10[5]
        subu .L1 a5,a4,a1:a0
        stw .D1 a0,*+a10[6]
        stw .D1 a1,*+a10[7]
        neg .L1 a1:a0,a3:a2
        stw .D1 a2,*+a10[8]
        stw .D1 a3,*+a10[9]
        abs .L1 a3:a2,a7:a6
        mv .L1 a7:a6,a9:a8
        stw .D1 a8,*+a10[10]
        stw .D1 a9,*+a10[11]
        norm .L1 a9:a8,a3
        stw .D1 a3,*+a10[12]
        cmpgt .L1 a5,a9:a8,a3
        stw .D1 a3,*+a10[13]
        cmpltu .L1 15,a9:a8,a3
        stw .D1 a3,*+a10[14]
        mvk .S1 -1,a12
        mvk .S1 0x7F,a13
        sadd .L1 a5,a13:a12,a1:a0
        stw .D1 a1,*+a10[15]
        mvk .S1 1,a11
        sadd .L1 a11,a13:a12,a1:a0
        stw .D1 a0,*+a10[16]
        stw .D1 a1,*+a10[17]
        sat .L1 a13:a12,a3
        stw .D1 a3,*+a10[18]
        shru .S1 a13:a12,4,a1:a0
        stw .D1 a0,*+a10[19]
        stw .D1 a1,*+a10[20]
        shl .S1 a13:a12,1,a1:a0
        stw .D1 a1,*+a10[21]
    }
    if (r[0] != -2) return 1;
    if (r[1] != 0) return 2;
    if (r[2] != -3) return 3;
    if (r[3] != 0) return 4;
    if (r[4] != -2147483648) return 5;
    if (r[5] != 255) return 6;
    if (r[6] != -2147483648) return 7;
    if (r[7] != 0) return 8;
    if (r[8] != -2147483648) return 9;
    if (r[9] != 255) return 10;
    if (r[10] != -2147483648) return 11;
    if (r[11] != 0) return 12;
    if (r[12] != 7) return 13;
    if (r[13] != 0) return 14;
    if (r[14] != 1) return 15;
    if (r[15] != 0x7F) return 16;
    if (r[16] != -1) return 17;
    if (r[17] != 0x7F) return 18;
    if (r[18] != 2147483647) return 19;
    if (r[19] != -1) return 20;
    if (r[20] != 7) return 21;
    if (r[21] != 255) return 22;
    return 100;
}
