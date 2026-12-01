// Procedure calls and miscellaneous instructions: CALLS and CALLG (a register-save entry mask,
// arguments through AP, RET popping CALLS's arguments and restoring the saved registers),
// PUSHR/POPR, MOVPSL with BISPSW/BICPSW, INDEX, NOP; and the six queue instructions: INSQUE/
// REMQUE on an absolute queue, INSQHI/INSQTI/REMQHI/REMQTI on a self-relative queue whose header
// and entries are quadword aligned.
// EXPECT_BYTES: fb 02 ef
// EXPECT_BYTES: fa ef
// EXPECT_BYTES: bb 0c
// EXPECT_BYTES: ba 0c
// EXPECT_BYTES: 0a 03 01 0a 04 00 54
// EXPECT_BYTES: 5d a4 10 64
// EXPECT_REG: r0 00000000
int out[20];
int want[20] = {12, 0x66, 1000, 7, 30, 0x2, 0x8, 0, 64, 1,
                1, 2, 1, 2, 0, 0, 3, 2, 1, 1};
int args[3] = {2, 5, 25};
int hdr[2];
int e1[3];
int e2[3];
int e3[3];
int qbuf[16];
int main() {
    int i;
#if defined(__VAX__)
    asm {
        ; CALLS with two pushed arguments: proc returns arg1 + arg2 and clobbers saved r6
        movl #0x66,r6
        pushl #5
        pushl #7
        calls #2,proc
        movl r0,g_out
        movl r6,g_out+4
        ; CALLG with an argument list in memory: proc2 returns arg1 * arg2 * 8
        callg g_args,proc2
        movl r0,g_out+8
        brw procs_end
    proc:
        .word 0x0040
        addl3 4(ap),8(ap),r0
        movl #0x99,r6
        ret
    proc2:
        .word 0
        mull3 4(ap),8(ap),r0
        mull2 #8,r0
        ret
    procs_end:
        ; PUSHR/POPR
        movl #7,r2
        movl #30,r3
        pushr #0x0c
        clrl r2
        clrl r3
        popr #0x0c
        movl r2,g_out+12
        movl r3,g_out+16
        ; BISPSW/BICPSW and MOVPSL: set V, then N, then clear both
        bicpsw #0x0f
        bispsw #0x02
        movpsl r1
        bicl3 #-16,r1,g_out+20
        bicpsw #0x02
        bispsw #0x08
        movpsl r1
        bicl3 #-16,r1,g_out+24
        bicpsw #0x0f
        movpsl r1
        bicl3 #-16,r1,g_out+28
        ; INDEX: indexout = (indexin + subscript) * size: (0 + 3) * 4 = 12, then (12 + 4) * 4 = 64
        index #3,#1,#10,#4,#0,r4
        movl #4,r5
        index r5,#1,#10,#4,r4,g_out+32
        nop
        movl #1,g_out+36
        ; INSQUE/REMQUE: build hdr -> e1 -> e2 -> e3
        moval g_hdr,g_hdr
        moval g_hdr,g_hdr+4
        movl #1,g_e1+8
        movl #2,g_e2+8
        movl #3,g_e3+8
        insque g_e1,g_hdr
        insque g_e2,@g_hdr+4
        insque g_e3,@g_hdr+4
        movl g_hdr,r1
        movl 8(r1),g_out+40
        movl (r1),r1
        movl 8(r1),g_out+44
        remque @g_hdr,r2
        movl 8(r2),g_out+48
        remque @g_hdr,r2
        movl 8(r2),g_out+52
        remque @g_hdr,r2
        movl g_hdr,r3
        moval g_hdr,r4
        subl3 r4,r3,g_out+56
        ; INSQTI/INSQHI/REMQHI/REMQTI: header at r4, entries at r4+16, r4+32, r4+48
        moval g_qbuf+7,r4
        bicl2 #7,r4
        clrq (r4)
        movl #1,24(r4)
        movl #2,40(r4)
        movl #3,56(r4)
        insqti 16(r4),(r4)
        insqti 32(r4),(r4)
        insqhi 48(r4),(r4)
        movpsl r1
        bicl3 #-16,r1,g_out+60
        remqhi (r4),r5
        movl 8(r5),g_out+64
        remqti (r4),r5
        movl 8(r5),g_out+68
        remqhi (r4),r5
        movl 8(r5),g_out+72
        movl (r4),r1
        addl3 #1,r1,g_out+76
    }
#endif
    for (i = 0; i < 20; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
