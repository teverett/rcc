// EXPECT: 2516
// SHL.W by #4, SHA.W by R1H = -2 (arithmetic right), ROT.W #1 (bit 15 into bit 0),
// SHL.L #-8 on R3R1, ROLC.W with carry set: 0x1234<<4 = 0x2340, >>2 = 0x08D0; ROT 0x8001 = 3;
// 0x00010000>>8 = 0x100; ROLC 0 with C=1 = 1. Sum 0x09D4 = 2516.
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 0x1234,r0
        shl.w 4,r0
        mov.b -2,r1h
        sha.w r1h,r0
        mov.w 0x8001,r1
        rot.w 1,r1
        add.w r1,r0
        mov.w 1,r3
        mov.w 0,r1
        shl.l -8,r3r1
        add.w r1,r0
        fset c
        mov.w 0,r2
        rolc.w r2
        add.w r2,r0
        mov.w r0,g_result
    }
#endif
    return result;
}
