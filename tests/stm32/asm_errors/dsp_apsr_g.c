// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: writing the GE bits ('apsr_g') needs the ARMv7E-M DSP extension
// rcc rejects this asm block: the APSR GE bits exist only with the DSP extension.
int main() {
#if defined(__STM32__)
    asm {
        nop
        msr apsr_g, r0
        nop
    }
#endif
    return 0;
}
