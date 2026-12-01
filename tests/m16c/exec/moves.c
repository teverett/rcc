// EXPECT: 3888
// MOV dsp:8[SP], STE/LDE (abs20 and [A1A0]), XCHG and MOVHL/MOVLH: 1234 three times, plus
// r0l = 0x50 -> MOVHL 0xAB -> 0x5A -> MOVLH 0xAB -> 0xBA = 186.
int w;
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 1234,r0
        push.w r0
        mov.w [sp+0],r1
        pop.w r3
        ste.w r1,g_w
        lde.w g_w,r2
        mova g_w,a0
        mov.w 0,a1
        lde.w [a1a0],r0
        xchg.w r0,r3
        add.w r1,r3
        add.w r2,r3
        mov.b 0xab,r1l
        mov.b 0x50,r0l
        movhl r1l,r0l
        movlh r1l,r0l
        mov.b 0,r0h
        add.w r3,r0
        mov.w r0,g_result
    }
#endif
    return result;
}
