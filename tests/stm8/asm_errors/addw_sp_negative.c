// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is out of range 0-255
// rcc rejects this asm block: ADDW SP takes an unsigned byte.
int main() {
#if defined(__STM8__)
    asm {
        nop
        addw sp,#-2
        nop
    }
#endif
    return 0;
}
