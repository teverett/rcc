// EXPECT: 15367
// ADJNZ.W counts r1 5 -> 0 (r0 = 5*3 = 15); SBJNZ.B steps r1l 4 -> 2 -> 0 (r0 = 35); then
// CMP sets Z so STZX stores 7 into r0l, and with Z clear STZ skips and STNZ stores 60 into r0h.
int result;
int main() {
#if defined(__M16C__)
    asm {
        mov.w 0,r0
        mov.w 5,r1
    Lp:
        add.w 3,r0
        adjnz.w -1,r1,Lp
        mov.b 4,r1l
    Lq:
        add.w 10,r0
        sbjnz.b 2,r1l,Lq
        cmp.w 35,r0
        stzx 7,9,r0l
        cmp.w 0,r0
        stz 50,r0l
        stnz 60,r0h
        mov.w r0,g_result
    }
#endif
    return result;
}
