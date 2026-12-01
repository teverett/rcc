// EXPECT: 100
//
// Loads and stores through asm { }: every address mode of SPRU733A Table C-3 (constant and
// register offsets, pre/post increment/decrement), byte/halfword/word/doubleword sizes with
// LDB/LDH sign extension and LDBU/LDHU zero extension, the 15-bit-offset forms through B14, and
// the 4 load delay slots (a register read one cycle early still holds its old value).
int d[8];
int r[28];

int main() {
    d[0] = 0x80FF7F01;
    d[1] = 0x12345678;
    d[2] = -2;
    d[3] = 77;
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        mvkl g_d,b4
        mvkh g_d,b4
        ldb .D2 *b4,a3
        nop 4
        stw .D1 a3,*+a10[0]
        ldb .D2 *+b4[1],a3
        nop 4
        stw .D1 a3,*+a10[1]
        ldbu .D2 *+b4[1],a3
        nop 4
        stw .D1 a3,*+a10[2]
        ldh .D2 *+b4[1],a3
        nop 4
        stw .D1 a3,*+a10[3]
        ldhu .D2 *+b4(2),a3
        nop 4
        stw .D1 a3,*+a10[4]
        ldw .D2 *+b4[1],a3
        nop 4
        stw .D1 a3,*+a10[5]
        mv .L2 b4,b5
        ldw .D2 *b5++[2],a3
        nop 4
        stw .D1 a3,*+a10[6]
        ldw .D2 *b5--,a3
        nop 4
        stw .D1 a3,*+a10[7]
        ldw .D2 *--b5[1],a3
        nop 4
        stw .D1 a3,*+a10[8]
        sub .L2 b5,b4,b6
        stw .D1 b6,*+a10[9]
        mvk .S2 3,b7
        ldw .D2 *+b4[b7],a3
        nop 4
        stw .D1 a3,*+a10[10]
        ldw .D2 *++b5[b7],a3
        nop 4
        stw .D1 a3,*+a10[11]
        ldw .D2 *-b5[b7],a3
        nop 4
        stw .D1 a3,*+a10[12]
        lddw .D2 *b4,a1:a0
        nop 4
        stw .D1 a0,*+a10[13]
        stw .D1 a1,*+a10[14]
        mvk .S1 -7,a4
        stb .D2 a4,*+b4[16]
        sth .D2 a4,*+b4[9]
        stw .D2 a4,*+b4[5]
        ldbu .D2 *+b4[16],a3
        nop 4
        stw .D1 a3,*+a10[15]
        ldh .D2 *+b4[9],a3
        nop 4
        stw .D1 a3,*+a10[16]
        ldw .D2 *+b4[5],a3
        nop 4
        stw .D1 a3,*+a10[17]
        mv .L1X b14,a12
        mvkl g_d-256,b14
        mvkh g_d-256,b14
        stw .D2 a4,*+b14[95]
        ldw .D2 *+b14(380),a3
        nop 4
        mv .L2X a12,b14
        stw .D1 a3,*+a10[18]
        mvk .S1 5,a3
        ldw .D2 *+b4[1],a3
        stw .D1 a3,*+a10[19]
        nop 3
        stw .D1 a3,*+a10[20]
        addaw .D1 a10,24,a11
        stw .D1 a4,*a11++
        stw .D1 a4,*a11++[2]
        sub .L1 a11,a10,a3
        stw .D1 a3,*+a10[21]
    }
    if (r[0] != 1) return 1;
    if (r[1] != 127) return 2;
    if (r[2] != 127) return 3;
    if (r[3] != -32513) return 4;
    if (r[4] != 33023) return 5;
    if (r[5] != 0x12345678) return 6;
    if (r[6] != d[0]) return 7;
    if (r[7] != -2) return 8;
    if (r[8] != d[0]) return 9;
    if (r[9] != 0) return 10;
    if (r[10] != 77) return 11;
    if (r[11] != 77) return 12;
    if (r[12] != d[0]) return 13;
    if (r[13] != d[0]) return 14;
    if (r[14] != 0x12345678) return 15;
    if (r[15] != 249) return 16;
    if (r[16] != -7) return 17;
    if (r[17] != -7) return 18;
    if (r[18] != -7) return 19;
    if (r[19] != 5) return 20;
    if (r[20] != 0x12345678) return 21;
    if (r[21] != 108) return 22;
    if (r[24] != -7 || r[25] != -7) return 24;
    if (r[23] != -7) return 23;
    return 100;
}
