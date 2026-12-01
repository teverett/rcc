// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: integer register or a 0..255 literal
// rcc rejects this asm block: a memory operand in an operate instruction.
int main() {
#if defined(__alpha__)
    asm {
        nop
        addq t0,8(t1),t2
        nop
    }
#endif
    return 0;
}
