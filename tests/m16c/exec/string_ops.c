// EXPECT: 713
// SMOVF.B copies 4 bytes A0 -> A1 (R3 = count), SSTR.W stores R0 R3 times at A1, RMPA.W
// accumulates the sum of products into R2R0: 2*5 + 3*6 + 4*7 = 56; dst[3] = 4; fill[1] = 0x0101.
char src[4] = {1, 2, 3, 4};
char dst[4];
int fill[2];
int va[3] = {2, 3, 4};
int vb[3] = {5, 6, 7};
int result;
int main() {
#if defined(__M16C__)
    asm {
        mova g_src,a0
        mov.b 0,r1h
        mova g_dst,a1
        mov.w 4,r3
        smovf.b
        mova g_fill,a1
        mov.w 0x0101,r0
        mov.w 2,r3
        sstr.w
        mova g_va,a0
        mova g_vb,a1
        mov.w 3,r3
        mov.w 0,r0
        mov.w 0,r2
        rmpa.w
        mov.w r0,g_result
    }
#endif
    return result + dst[3] * 100 + fill[1];
}
