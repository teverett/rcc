// EXPECT: 100
//
// .S unit instructions through asm { }: arithmetic, logic, packed 16-bit ADD2/SUB2, every shift
// form (register and constant counts, 32- and 40-bit), SSHL saturation, the bit-field
// instructions in constant and register form, and the constant moves.
int r[26];

int main() {
    asm {
        mvkl g_r,a10
        mvkh g_r,a10
        mvk .S1 12,a4
        mvk .S2 5,b5
        add .S1X a4,b5,a3
        stw .D1 a3,*+a10[0]
        sub .S2 -16,b5,b3
        stw .D1 b3,*+a10[1]
        and .S1 a4,a4,a3
        xor .S1 -1,a4,a3
        stw .D1 a3,*+a10[2]
        or .S2X b5,a4,b3
        stw .D1 b3,*+a10[3]
        mvkl .S1 0x00030004,a6
        mvkh .S1 0x00030004,a6
        mvkl .S1 0x0001FFFF,a7
        mvkh .S1 0x0001FFFF,a7
        add2 .S1 a6,a7,a3
        stw .D1 a3,*+a10[4]
        sub2 .S1 a6,a7,a3
        stw .D1 a3,*+a10[5]
        shl .S1 a4,3,a3
        stw .D1 a3,*+a10[6]
        mvk .S1 -64,a8
        shr .S1 a8,2,a3
        stw .D1 a3,*+a10[7]
        shru .S1 a8,28,a3
        stw .D1 a3,*+a10[8]
        mvk .S1 33,a11
        shl .S1 a4,a11,a3
        stw .D1 a3,*+a10[9]
        shl .S1 a8,8,a1:a0
        stw .D1 a1,*+a10[10]
        shr .S1 a1:a0,4,a1:a0
        stw .D1 a0,*+a10[11]
        mvkl .S1 0x40000000,a9
        mvkh .S1 0x40000000,a9
        sshl .S1 a9,1,a3
        stw .D1 a3,*+a10[12]
        mvkl .S1 0x0ABCD000,a6
        mvkh .S1 0x0ABCD000,a6
        extu .S1 a6,4,20,a3
        stw .D1 a3,*+a10[13]
        ext .S1 a6,8,16,a3
        stw .D1 a3,*+a10[14]
        clr .S1 a6,12,23,a3
        stw .D1 a3,*+a10[15]
        set .S1 a6,0,3,a3
        stw .D1 a3,*+a10[16]
        mvk .S1 0x83,a7
        extu .S1 a6,a7,a3
        stw .D1 a3,*+a10[17]
        mvk .S1 0x63,a7
        set .S1 a6,a7,a3
        stw .D1 a3,*+a10[18]
        mvk .S1 -1,a3
        mvklh .S1 0x1234,a3
        stw .D1 a3,*+a10[19]
        mvk .S1 1000,a3
        addk .S1 -1001,a3
        stw .D1 a3,*+a10[20]
        mv .S1 a4,a3
        stw .D1 a3,*+a10[21]
        neg .S2X a4,b3
        stw .D1 b3,*+a10[22]
        not .S1 a4,a3
        stw .D1 a3,*+a10[23]
        zero .S2 b3
        stw .D1 b3,*+a10[24]
        shru .S1 a8,a7,a3
        stw .D1 a3,*+a10[25]
    }
    if (r[0] != 17) return 1;
    if (r[1] != -21) return 2;
    if (r[2] != -13) return 3;
    if (r[3] != 13) return 4;
    if (r[4] != 0x00040003) return 5;
    if (r[5] != 0x00020005) return 6;
    if (r[6] != 96) return 7;
    if (r[7] != -16) return 8;
    if (r[8] != 15) return 9;
    if (r[9] != 0) return 10;
    if (r[10] != 0xFF) return 11;
    if (r[11] != -1024) return 12;
    if (r[12] != 0x7FFFFFFF) return 13;
    if (r[13] != 0xABC) return 14;
    if (r[14] != -0x4330) return 15;
    if (r[15] != 0x0A000000) return 16;
    if (r[16] != 0x0ABCD00F) return 17;
    if (r[17] != 0x1579A000) return 18;
    if (r[18] != 0x0ABCD008) return 19;
    if (r[19] != 0x1234FFFF) return 20;
    if (r[20] != -1) return 21;
    if (r[21] != 12) return 22;
    if (r[22] != -12) return 23;
    if (r[23] != -13) return 24;
    if (r[24] != 0) return 25;
    if (r[25] != 0) return 26;
    return 100;
}
