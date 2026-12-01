// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'movl'
// rcc rejects this asm block: MOVL is the VAX's.
int main() {
#if defined(__PDP10__)
    asm {
        movl 1,2
    }
#endif
    return 0;
}
