// ARM mrs/msr banked register access.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/arm.txt).
// EXPECT_WORDS: 0xE1001200 0xE120F202 0xE1011200 0xE121F202 0xE1021200 0xE122F202
// EXPECT_WORDS: 0xE1031200 0xE123F202 0xE1041200 0xE124F202 0xE1051200 0xE125F202
// EXPECT_WORDS: 0xE1061200 0xE126F202 0xE1081200 0xE128F202 0xE1091200 0xE129F202
// EXPECT_WORDS: 0xE10A1200 0xE12AF202 0xE10B1200 0xE12BF202 0xE10C1200 0xE12CF202
// EXPECT_WORDS: 0xE10D1200 0xE12DF202 0xE10E1200 0xE12EF202 0xE1001300 0xE120F302
// EXPECT_WORDS: 0xE1011300 0xE121F302 0xE1021300 0xE122F302 0xE1031300 0xE123F302
// EXPECT_WORDS: 0xE1041300 0xE124F302 0xE1051300 0xE125F302 0xE1061300 0xE126F302
// EXPECT_WORDS: 0xE1071300 0xE127F302 0xE10C1300 0xE12CF302 0xE10D1300 0xE12DF302
// EXPECT_WORDS: 0xE10E1300 0xE12EF302 0xE10F1300 0xE12FF302 0xE14E1200 0xE16EF202
// EXPECT_WORDS: 0xE1401300 0xE160F302 0xE1421300 0xE162F302 0xE1441300 0xE164F302
// EXPECT_WORDS: 0xE1461300 0xE166F302 0xE14C1300 0xE16CF302 0xE14E1300 0xE16EF302
int main() {
#if defined(__ARMV7A__)
    asm {
        mrs r1, r8_usr
        msr r8_usr, r2
        mrs r1, r9_usr
        msr r9_usr, r2
        mrs r1, r10_usr
        msr r10_usr, r2
        mrs r1, r11_usr
        msr r11_usr, r2
        mrs r1, r12_usr
        msr r12_usr, r2
        mrs r1, sp_usr
        msr sp_usr, r2
        mrs r1, lr_usr
        msr lr_usr, r2
        mrs r1, r8_fiq
        msr r8_fiq, r2
        mrs r1, r9_fiq
        msr r9_fiq, r2
        mrs r1, r10_fiq
        msr r10_fiq, r2
        mrs r1, r11_fiq
        msr r11_fiq, r2
        mrs r1, r12_fiq
        msr r12_fiq, r2
        mrs r1, sp_fiq
        msr sp_fiq, r2
        mrs r1, lr_fiq
        msr lr_fiq, r2
        mrs r1, lr_irq
        msr lr_irq, r2
        mrs r1, sp_irq
        msr sp_irq, r2
        mrs r1, lr_svc
        msr lr_svc, r2
        mrs r1, sp_svc
        msr sp_svc, r2
        mrs r1, lr_abt
        msr lr_abt, r2
        mrs r1, sp_abt
        msr sp_abt, r2
        mrs r1, lr_und
        msr lr_und, r2
        mrs r1, sp_und
        msr sp_und, r2
        mrs r1, lr_mon
        msr lr_mon, r2
        mrs r1, sp_mon
        msr sp_mon, r2
        mrs r1, elr_hyp
        msr elr_hyp, r2
        mrs r1, sp_hyp
        msr sp_hyp, r2
        mrs r1, spsr_fiq
        msr spsr_fiq, r2
        mrs r1, spsr_irq
        msr spsr_irq, r2
        mrs r1, spsr_svc
        msr spsr_svc, r2
        mrs r1, spsr_abt
        msr spsr_abt, r2
        mrs r1, spsr_und
        msr spsr_und, r2
        mrs r1, spsr_mon
        msr spsr_mon, r2
        mrs r1, spsr_hyp
        msr spsr_hyp, r2
    }
#endif
    return 0;
}
