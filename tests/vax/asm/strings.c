// The character string instructions: MOVC3, MOVC5 (with fill), CMPC3, CMPC5, LOCC, SKPC, SCANC,
// SPANC, MATCHC, MOVTC, MOVTUC (stopping at its escape character) and CRC (CRC-16, polynomial
// 0xA001, of "123456789" is 0xBB3D). Results come from the destination strings and from the
// registers each instruction leaves (R0 = bytes remaining, R1/R3 = addresses).
// EXPECT_BYTES: 28 05 ef
// EXPECT_BYTES: 2c 03 ef
// EXPECT_BYTES: 0b ef
// EXPECT_BYTES: 39 02 ef
// EXPECT_REG: r0 00000000
int out[22];
int want[22] = {79, 5, 5, 42, 76, 0, 2, 0, 3, 2, 4, 3, 3, 0, 4, 0x6C6C6568, 111, 3, 6, 0x6568, 0xBB3D, 9};
char src[5] = {72, 69, 76, 76, 79};
char help[5] = {72, 69, 76, 80, 0};
char digits[9] = {49, 50, 51, 52, 53, 54, 55, 56, 57};
char dst[8];
char dst2[8];
char dst3[8];
char dst4[8];
char table[256];
char xlat[256];
int crctab[16] = {0, 52225, 55297, 5120, 61441, 15360, 10240, 58369, 40961, 27648, 30720, 46081, 20480, 39937, 34817, 17408};
int main() {
    int i;
#if defined(__VAX__)
    asm {
        ; MOVC3: R1 and R3 end just past the source and destination
        movc3 #5,g_src,g_dst
        movzbl g_dst+4,g_out
        moval g_src,r4
        subl3 r4,r1,g_out+4
        moval g_dst,r4
        subl3 r4,r3,g_out+8
        ; MOVC5: 3 source bytes then '*' fill up to 6
        movc5 #3,g_src,#42,#6,g_dst2
        movzbl g_dst2+5,g_out+12
        movzbl g_dst2+2,g_out+16
        ; CMPC3/CMPC5: R0 = bytes left at the first difference
        cmpc3 #5,g_src,g_dst
        movl r0,g_out+20
        cmpc3 #5,g_src,g_help
        movl r0,g_out+24
        cmpc5 #5,g_src,#0,#7,g_dst2
        cmpc5 #3,g_src,#42,#6,g_dst2
        movl r0,g_out+28
        ; LOCC finds 'L' with 3 bytes left; SKPC skips the leading 'H'
        locc #76,#5,g_src
        movl r0,g_out+32
        moval g_src,r4
        subl3 r4,r1,g_out+36
        skpc #72,#5,g_src
        movl r0,g_out+40
        ; SCANC stops at the first byte whose table entry has the mask bit; SPANC at the first without
        movb #1,g_table+76
        movb #2,g_table+72
        movb #2,g_table+69
        scanc #5,g_src,g_table,#1
        movl r0,g_out+44
        spanc #5,g_src,g_table,#2
        movl r0,g_out+48
        ; MATCHC finds "LL": R0 = 0, R3 just past the match
        matchc #2,g_src+2,#5,g_src
        movl r0,g_out+52
        moval g_src,r4
        subl3 r4,r3,g_out+56
        ; MOVTC through a table mapping H E L O to lower case
        clrl r1
    xl: movb r1,g_xlat[r1]
        aoblss #256,r1,xl
        movb #104,g_xlat+72
        movb #101,g_xlat+69
        movb #108,g_xlat+76
        movb #111,g_xlat+79
        movtc #5,g_src,#0,g_xlat,#5,g_dst3
        movl g_dst3,g_out+60
        movzbl g_dst3+4,g_out+64
        ; MOVTUC stops when a byte translates to the escape 'l': V set (and Z, equal lengths), R0 = 3
        movtuc #5,g_src,#108,g_xlat,#5,g_dst4
        movpsl r1
        movl r0,g_out+68
        bicl3 #-16,r1,g_out+72
        movzwl g_dst4,g_out+76
        ; CRC-16 of "123456789"
        crc g_crctab,#0,#9,g_digits
        movl r0,g_out+80
        moval g_digits,r4
        subl3 r4,r3,g_out+84
    }
#endif
    for (i = 0; i < 22; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
