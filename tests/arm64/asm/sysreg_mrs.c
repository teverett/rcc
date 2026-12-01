// AArch64 mrs.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm64.txt).
// EXPECT_WORDS: 0xD53B4203 0xD53B4223 0xD53B4403 0xD53B4423 0xD5384203 0xD5384103
// EXPECT_WORDS: 0xD53C4103 0xD53E4103 0xD5384003 0xD5384023 0xD53C4003 0xD53C4023
// EXPECT_WORDS: 0xD53E4003 0xD53E4023 0xD53BD043 0xD53BD063 0xD538D083 0xD53CD043
// EXPECT_WORDS: 0xD53ED043 0xD538D023 0xD5381003 0xD5381023 0xD5381043 0xD53C1003
// EXPECT_WORDS: 0xD53C1103 0xD53E1003 0xD53E1103 0xD5382003 0xD5382023 0xD5382043
// EXPECT_WORDS: 0xD53C2003 0xD53C2043 0xD53C2103 0xD53E2003 0xD53E2043 0xD5385203
// EXPECT_WORDS: 0xD53C5203 0xD53E5203 0xD5386003 0xD53C6003 0xD53E6003 0xD5387403
// EXPECT_WORDS: 0xD538A203 0xD53CA203 0xD53EA203 0xD538C003 0xD53CC003 0xD53EC003
// EXPECT_WORDS: 0xD53BE003 0xD538E103 0xD53BE203 0xD53BE223 0xD53BE243 0xD53BE303
// EXPECT_WORDS: 0xD53BE323 0xD53BE343 0xD53CE063 0xD5300243 0xD5384243 0xD538C103
// EXPECT_WORDS: 0xD5380003 0xD53800A3 0xD53800C3 0xD5380403 0xD5380503 0xD5380603
// EXPECT_WORDS: 0xD5380703 0xD53B0023 0xD53B00E3 0xD53BE023 0xD53BE043 0xD5301183
// EXPECT_WORDS: 0xD538F200 0xD5370FFE 0xD53B421F
int main() {
#if defined(__aarch64__)
    asm {
        mrs x3, nzcv
        mrs x3, daif
        mrs x3, fpcr
        mrs x3, fpsr
        mrs x3, spsel
        mrs x3, sp_el0
        mrs x3, sp_el1
        mrs x3, sp_el2
        mrs x3, spsr_el1
        mrs x3, elr_el1
        mrs x3, spsr_el2
        mrs x3, elr_el2
        mrs x3, spsr_el3
        mrs x3, elr_el3
        mrs x3, tpidr_el0
        mrs x3, tpidrro_el0
        mrs x3, tpidr_el1
        mrs x3, tpidr_el2
        mrs x3, tpidr_el3
        mrs x3, contextidr_el1
        mrs x3, sctlr_el1
        mrs x3, actlr_el1
        mrs x3, cpacr_el1
        mrs x3, sctlr_el2
        mrs x3, hcr_el2
        mrs x3, sctlr_el3
        mrs x3, scr_el3
        mrs x3, ttbr0_el1
        mrs x3, ttbr1_el1
        mrs x3, tcr_el1
        mrs x3, ttbr0_el2
        mrs x3, tcr_el2
        mrs x3, vttbr_el2
        mrs x3, ttbr0_el3
        mrs x3, tcr_el3
        mrs x3, esr_el1
        mrs x3, esr_el2
        mrs x3, esr_el3
        mrs x3, far_el1
        mrs x3, far_el2
        mrs x3, far_el3
        mrs x3, par_el1
        mrs x3, mair_el1
        mrs x3, mair_el2
        mrs x3, mair_el3
        mrs x3, vbar_el1
        mrs x3, vbar_el2
        mrs x3, vbar_el3
        mrs x3, cntfrq_el0
        mrs x3, cntkctl_el1
        mrs x3, cntp_tval_el0
        mrs x3, cntp_ctl_el0
        mrs x3, cntp_cval_el0
        mrs x3, cntv_tval_el0
        mrs x3, cntv_ctl_el0
        mrs x3, cntv_cval_el0
        mrs x3, cntvoff_el2
        mrs x3, mdscr_el1
        mrs x3, currentel
        mrs x3, isr_el1
        mrs x3, midr_el1
        mrs x3, mpidr_el1
        mrs x3, revidr_el1
        mrs x3, id_aa64pfr0_el1
        mrs x3, id_aa64dfr0_el1
        mrs x3, id_aa64isar0_el1
        mrs x3, id_aa64mmfr0_el1
        mrs x3, ctr_el0
        mrs x3, dczid_el0
        mrs x3, cntpct_el0
        mrs x3, cntvct_el0
        mrs x3, oslsr_el1
        mrs x0, s3_0_c15_c2_0
        mrs x30, s2_7_c0_c15_7
        mrs xzr, nzcv
    }
#endif
    return 0;
}
