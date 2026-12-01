// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'movw'
// rcc rejects this asm block: an ARM/STM32 Thumb-2 instruction.
int main() {
#if defined(__STM8__)
    asm {
        nop
        movw r0,#1
        nop
    }
#endif
    return 0;
}
