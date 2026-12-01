// EXPECT: 2795
// MUL.W (signed 32-bit product in R2R0), DIV.W (truncating), DIVX.W (remainder takes the
// divisor's sign), DIVU.W and MULU.B: -7*3 = -21; -21/3 = -7; -22 DIVX 5 = -5 rem 3;
// 100 DIVU 7 = 14 rem 2; 14*200 = 2800; 2800 + 2 + (-7) = 2795.
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w -7,r0
        mov.w 3,r1
        mul.w r1,r0
        div.w r1
        mov.w r0,a0
        mov.w -22,r0
        exts.w r0
        divx.w 5
        mov.w r2,a1
        mov.w 100,r0
        mov.w 0,r2
        divu.w 7
        mulu.b 200,r0l
        add.w r2,r0
        add.w a0,r0
        sub.w a1,r0
        add.w 3,r0
        mov.w r0,g_result
    }
#endif
    return result;
}
