// Privileged, system and slave-processor instructions from a C asm block: LPR/SPR on the
// dedicated registers, BICPSR/BISPSR, ADJSP, SETCFG, RETT/RETI, SVC/BPT/FLAG/DIA/WAIT/NOP, the
// MMU's LMR/SMR/RDVAL/WRVAL, the NS32532's CINV, and the custom slave formats 15.0/15.1/15.5/
// 15.7. None of it runs: a BR skips the block.
// EXPECT_BYTES: ef 0c
// EXPECT_BYTES: 0e 8b 07
// EXPECT_BYTES: 1e 0b 0e
// EXPECT_BYTES: 1e 03 68 04
// EXPECT_BYTES: 1e a7 0b
// EXPECT_BYTES: b6 81 08
// EXPECT_BYTES: 16 03 68 04
// EXPECT_BYTES: 16 ab 0a
// EXPECT_BYTES: 36 84 08
int main() {
#if defined(__NS32K__)
    asm {
        br skip
        lprd sp, r1
        lprw psr, $0x0800
        sprd intbase, r2
        sprd mod, r3
        lprd sb, $0x2000
        bicpsrw r1
        bispsrb $0x20
        adjspd r1
        setcfg [i,f,m,c]
        rett 8
        reti
        svc
        bpt
        flag
        dia
        wait
        nop
        lmr ptb0, r1
        smr msr, r2
        rdval 4(r5)
        wrval 0(r0)
        cinv [a,i,d], r1
        ccal0d r1, r2
        cmov3q 0(r0), 8(r0)
        ccmp1d r1, $7
        ccal9q r2, r3
        catst0 4(r5)
        lcr 5, r1
        scr 2, r3
        ccv3bd r1, r2
        ccv0qw r1, r2
        lcsr r1
        scsr r2
        ccv4dq r1, r2
        ccv5qd r1, r2
    skip:
    }
#endif
    return 0;
}
