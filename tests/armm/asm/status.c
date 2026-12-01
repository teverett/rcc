// ARMv7-M MRS/MSR special registers encodings.
// Assembled through an asm block; the linked image must contain these halfwords in order
// (expected values from tests/isa/armm.txt).
// EXPECT_HALFWORDS: 0xF3EF 0x8000 0xF3EF 0x8C00 0xF3EF 0x8001 0xF3EF 0x8C01 0xF3EF 0x8002
// EXPECT_HALFWORDS: 0xF3EF 0x8C02 0xF3EF 0x8003 0xF3EF 0x8C03 0xF3EF 0x8005 0xF3EF 0x8C05
// EXPECT_HALFWORDS: 0xF3EF 0x8006 0xF3EF 0x8C06 0xF3EF 0x8007 0xF3EF 0x8C07 0xF3EF 0x8008
// EXPECT_HALFWORDS: 0xF3EF 0x8C08 0xF3EF 0x8009 0xF3EF 0x8C09 0xF3EF 0x8010 0xF3EF 0x8C10
// EXPECT_HALFWORDS: 0xF3EF 0x8011 0xF3EF 0x8C11 0xF3EF 0x8012 0xF3EF 0x8C12 0xF3EF 0x8013
// EXPECT_HALFWORDS: 0xF3EF 0x8C13 0xF3EF 0x8014 0xF3EF 0x8C14 0xF380 0x8800 0xF38C 0x8800
// EXPECT_HALFWORDS: 0xF380 0x8801 0xF38C 0x8801 0xF380 0x8802 0xF38C 0x8802 0xF380 0x8803
// EXPECT_HALFWORDS: 0xF38C 0x8803 0xF380 0x8805 0xF38C 0x8805 0xF380 0x8806 0xF38C 0x8806
// EXPECT_HALFWORDS: 0xF380 0x8807 0xF38C 0x8807 0xF380 0x8808 0xF38C 0x8808 0xF380 0x8809
// EXPECT_HALFWORDS: 0xF38C 0x8809 0xF380 0x8810 0xF38C 0x8810 0xF380 0x8811 0xF38C 0x8811
// EXPECT_HALFWORDS: 0xF380 0x8812 0xF38C 0x8812 0xF380 0x8813 0xF38C 0x8813 0xF380 0x8814
// EXPECT_HALFWORDS: 0xF38C 0x8814 0xF381 0x8800 0xF381 0x8801 0xBF04 0xF3EF 0x8010 0xF381
// EXPECT_HALFWORDS: 0x8811
int main() {
#if defined(__CORTEX_M3__)
    asm {
        mrs r0, apsr
        mrs r12, apsr
        mrs r0, iapsr
        mrs r12, iapsr
        mrs r0, eapsr
        mrs r12, eapsr
        mrs r0, xpsr
        mrs r12, xpsr
        mrs r0, ipsr
        mrs r12, ipsr
        mrs r0, epsr
        mrs r12, epsr
        mrs r0, iepsr
        mrs r12, iepsr
        mrs r0, msp
        mrs r12, msp
        mrs r0, psp
        mrs r12, psp
        mrs r0, primask
        mrs r12, primask
        mrs r0, basepri
        mrs r12, basepri
        mrs r0, basepri_max
        mrs r12, basepri_max
        mrs r0, faultmask
        mrs r12, faultmask
        mrs r0, control
        mrs r12, control
        msr apsr_nzcvq, r0
        msr apsr_nzcvq, r12
        msr iapsr_nzcvq, r0
        msr iapsr_nzcvq, r12
        msr eapsr_nzcvq, r0
        msr eapsr_nzcvq, r12
        msr xpsr_nzcvq, r0
        msr xpsr_nzcvq, r12
        msr ipsr, r0
        msr ipsr, r12
        msr epsr, r0
        msr epsr, r12
        msr iepsr, r0
        msr iepsr, r12
        msr msp, r0
        msr msp, r12
        msr psp, r0
        msr psp, r12
        msr primask, r0
        msr primask, r12
        msr basepri, r0
        msr basepri, r12
        msr basepri_max, r0
        msr basepri_max, r12
        msr faultmask, r0
        msr faultmask, r12
        msr control, r0
        msr control, r12
        msr apsr, r1
        msr iapsr, r1
        itt eq
        mrseq r0, primask
        msreq basepri, r1
    }
#endif
    return 0;
}
