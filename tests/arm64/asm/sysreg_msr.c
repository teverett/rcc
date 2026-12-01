// AArch64 msr (register and pstate).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD50041BF 0xD50040BF 0xD50340DF 0xD50342DF 0xD5034FDF 0xD50340FF
// EXPECT_WORDS: 0xD50342FF 0xD5034FFF 0xD51B4203 0xD51B4223 0xD51B4403 0xD51B4423
// EXPECT_WORDS: 0xD5184203 0xD5184103 0xD51C4103 0xD51E4103 0xD5184003 0xD5184023
// EXPECT_WORDS: 0xD51C4003 0xD51C4023 0xD51E4003 0xD51E4023 0xD51BD043 0xD51BD063
// EXPECT_WORDS: 0xD518D083 0xD51CD043 0xD51ED043 0xD518D023 0xD5181003 0xD5181023
// EXPECT_WORDS: 0xD5181043 0xD51C1003 0xD51C1103 0xD51E1003 0xD51E1103 0xD5182003
// EXPECT_WORDS: 0xD5182023 0xD5182043 0xD51C2003 0xD51C2043 0xD51C2103 0xD51E2003
// EXPECT_WORDS: 0xD51E2043 0xD5185203 0xD51C5203 0xD51E5203 0xD5186003 0xD51C6003
// EXPECT_WORDS: 0xD51E6003 0xD5187403 0xD518A203 0xD51CA203 0xD51EA203 0xD518C003
// EXPECT_WORDS: 0xD51CC003 0xD51EC003 0xD51BE003 0xD518E103 0xD51BE203 0xD51BE223
// EXPECT_WORDS: 0xD51BE243 0xD51BE303 0xD51BE323 0xD51BE343 0xD51CE063 0xD5100243
// EXPECT_WORDS: 0xD5101083 0xD519B045
int main() {
#if defined(__aarch64__)
    asm {
        msr spsel, 1
        msr spsel, 0
        msr daifset, 0
        msr daifset, 2
        msr daifset, 15
        msr daifclr, 0
        msr daifclr, 2
        msr daifclr, 15
        msr nzcv, x3
        msr daif, x3
        msr fpcr, x3
        msr fpsr, x3
        msr spsel, x3
        msr sp_el0, x3
        msr sp_el1, x3
        msr sp_el2, x3
        msr spsr_el1, x3
        msr elr_el1, x3
        msr spsr_el2, x3
        msr elr_el2, x3
        msr spsr_el3, x3
        msr elr_el3, x3
        msr tpidr_el0, x3
        msr tpidrro_el0, x3
        msr tpidr_el1, x3
        msr tpidr_el2, x3
        msr tpidr_el3, x3
        msr contextidr_el1, x3
        msr sctlr_el1, x3
        msr actlr_el1, x3
        msr cpacr_el1, x3
        msr sctlr_el2, x3
        msr hcr_el2, x3
        msr sctlr_el3, x3
        msr scr_el3, x3
        msr ttbr0_el1, x3
        msr ttbr1_el1, x3
        msr tcr_el1, x3
        msr ttbr0_el2, x3
        msr tcr_el2, x3
        msr vttbr_el2, x3
        msr ttbr0_el3, x3
        msr tcr_el3, x3
        msr esr_el1, x3
        msr esr_el2, x3
        msr esr_el3, x3
        msr far_el1, x3
        msr far_el2, x3
        msr far_el3, x3
        msr par_el1, x3
        msr mair_el1, x3
        msr mair_el2, x3
        msr mair_el3, x3
        msr vbar_el1, x3
        msr vbar_el2, x3
        msr vbar_el3, x3
        msr cntfrq_el0, x3
        msr cntkctl_el1, x3
        msr cntp_tval_el0, x3
        msr cntp_ctl_el0, x3
        msr cntp_cval_el0, x3
        msr cntv_tval_el0, x3
        msr cntv_ctl_el0, x3
        msr cntv_cval_el0, x3
        msr cntvoff_el2, x3
        msr mdscr_el1, x3
        msr oslar_el1, x3
        msr s3_1_c11_c0_2, x5
    }
#endif
    return 0;
}
