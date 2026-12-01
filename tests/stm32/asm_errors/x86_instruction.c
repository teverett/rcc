// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'cpuid'
// rcc rejects this asm block: CPUID is an x86 instruction.
int main() {
#if defined(__STM32__)
    asm {
        cpuid
    }
#endif
    return 0;
}
