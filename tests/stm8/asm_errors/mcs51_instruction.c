// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'movx'
// rcc rejects this asm block: an 8051 external-RAM move.
int main() {
#if defined(__STM8__)
    asm {
        nop
        movx a,@dptr
        nop
    }
#endif
    return 0;
}
