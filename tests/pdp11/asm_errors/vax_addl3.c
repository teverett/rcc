// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'addl3'
// rcc rejects this asm block: ADDL3 is the VAX's.
int main() {
#if defined(__PDP11__)
    asm {
        addl3 r0,r1,r2
    }
#endif
    return 0;
}
