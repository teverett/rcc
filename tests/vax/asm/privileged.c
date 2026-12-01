// Privileged and exception instructions, run in kernel mode with memory mapping off: MTPR/MFPR
// (IPL and SCBB), BPT, XFC and BUGW/BUGL faulting through a System Control Block whose handlers
// skip the faulting instruction and return with REI, PROBER/PROBEW, LDPCTX (loading R0, AP, FP
// and the kernel stack from a process control block, then REI into it), CHMK/CHME/CHMS/CHMU
// trapping with their sign-extended code (which needs the kernel stack, not the interrupt stack),
// and SVPCTX (saving the context back and returning to the interrupt stack).
// EXPECT_BYTES: da 51 11
// EXPECT_BYTES: db 12 ef
// EXPECT_BYTES: 03
// EXPECT_BYTES: ff fe 34 12
// EXPECT_BYTES: ff fd 78 56 34 12
// EXPECT_BYTES: 06
// EXPECT_BYTES: bc 01
// EXPECT_BYTES: bf 8f fe ff
// EXPECT_BYTES: 07
// EXPECT_REG: r0 00000000
int out[16];
int want[16] = {0x1F, 0x10, 0x10, 1, 1, 2, 0, 0, 0x1234, 1, 2, 3, -2, 0x5678, 1, 1};
char scb[2048];
int pcb[25];
int kstack[64];
int skip;
int main() {
    int i;
#if defined(__VAX__)
    asm {
        ; a page-aligned SCB in r1; handler stubs `jmp @#handler` at 8-byte slots from r1+0x400
        moval g_scb+511,r1
        bicl2 #511,r1
        mtpr r1,#17
        mfpr #17,r2
        cmpl r2,r1
        bneq bad_scbb
        mfpr #18,g_out
        brb scbb_ok
    bad_scbb:
        movl #-1,g_out
    scbb_ok:
        movab 0x400(r1),r2
        moval h_rsv,r3
        movl #0x10,r4
        bsbw stub
        moval h_xfc,r3
        movl #0x14,r4
        bsbw stub
        moval h_bpt,r3
        movl #0x2c,r4
        bsbw stub
        moval h_chmk,r3
        movl #0x40,r4
        bsbw stub
        moval h_chme,r3
        movl #0x44,r4
        bsbw stub
        moval h_chms,r3
        movl #0x48,r4
        bsbw stub
        moval h_chmu,r3
        movl #0x4c,r4
        bsbw stub
        brw setup_done
        ; writes `jmp @#r3` at r2, points vector r4 of the SCB at r1 to it, advances r2
    stub:
        movb #0x17,(r2)
        movb #0x9f,1(r2)
        movl r3,2(r2)
        addl3 r1,r4,r5
        movl r2,(r5)
        addl2 #8,r2
        rsb
    h_rsv:
        addl2 g_skip,(sp)
        incl g_out+20
        rei
    h_xfc:
        incl (sp)
        incl g_out+16
        rei
    h_bpt:
        incl (sp)
        incl g_out+12
        rei
    h_chmk:
        movl (sp)+,g_out+36
        rei
    h_chme:
        movl (sp)+,g_out+40
        rei
    h_chms:
        movl (sp)+,g_out+44
        rei
    h_chmu:
        movl (sp)+,g_out+48
        rei
    setup_done:
        ; MTPR/MFPR on IPL (18), seen in the PSL too
        mtpr #0x10,#18
        mfpr #18,g_out+4
        movpsl r2
        extzv #16,#5,r2,g_out+8
        mtpr #0x1f,#18
        ; BPT, XFC, BUGW and BUGL fault and are skipped by their handlers
        bpt
        xfc
        movl #4,g_skip
        bugw 0x1234
        movl #6,g_skip
        bugl 0x12345678
        ; PROBER/PROBEW: with mapping off every page is accessible (Z clear)
        prober #0,#4,g_out
        movpsl r2
        bicl3 #-5,r2,g_out+24
        probew #3,#4,g_out
        movpsl r2
        bicl3 #-5,r2,g_out+28
        ; LDPCTX from a longword-aligned PCB: R0 = 0x1234, AP/FP kept, kernel stack at the top of kstack,
        ; PC = in_process, PSL = kernel mode, IPL 0x1F, not on the interrupt stack
        moval g_pcb+3,r2
        bicl2 #3,r2
        moval g_kstack+256,r3
        bicl3 #3,r3,(r2)
        movl #0x1234,16(r2)
        movl ap,64(r2)
        movl fp,68(r2)
        moval in_process,72(r2)
        movl #0x001f0000,76(r2)
        movl #0x80000000,80(r2)
        movl #0x7f800000,88(r2)
        mtpr r2,#16
        ldpctx
        rei
    in_process:
        movl r0,g_out+32
        chmk #1
        chme #2
        chms #3
        chmu #-2
        ; SVPCTX saves R0 and the PC/PSL pushed here, then returns to the interrupt stack
        movl #0x5678,r0
        pushl #0x001f0000
        pushab after_svpctx
        svpctx
        moval g_pcb+3,r3
        bicl2 #3,r3
        movl 16(r3),g_out+52
        moval after_svpctx,r2
        cmpl r2,72(r3)
        bneq bad_pc
        movl #1,g_out+56
    bad_pc:
        movpsl r2
        extzv #26,#1,r2,g_out+60
    after_svpctx:
    }
#endif
    for (i = 0; i < 16; i++) {
        if (out[i] != want[i]) return i + 1;
    }
    return 0;
}
