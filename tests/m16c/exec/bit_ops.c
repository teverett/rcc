// EXPECT: 87
// BSET/BCLR/BNOT/BTST/BMcnd/BAND/BNTST on a register, then BSET [A1] through a bit address
// (byte address * 8 + bit) built with MOVA: r0 ends 0x8053, masked to 0x53 = 83, plus bit 2
// of `b` = 4.
char b;
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 0,r0
        bset 5,r0
        bset 15,r0
        bclr 5,r0
        bnot 0,r0
        btst 0,r0
        bmc 1,r0
        btst 2,r0
        bmc 3,r0
        bmnc 4,r0
        fset c
        band 4,r0
        bmc 6,r0
        bntst 15,r0
        bmc 7,r0
        and.w 0x7fff,r0
        mova g_b,a1
        shl.w 3,a1
        add.w 2,a1
        bset [a1]
        mov.w r0,g_result
    }
#endif
    return result + b;
}
