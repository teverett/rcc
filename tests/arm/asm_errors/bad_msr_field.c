// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be a status register with fields
// rcc rejects this asm block: an MSR field letter that does not exist.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        msr cpsr_q, r0
        nop
    }
#endif
    return 0;
}
