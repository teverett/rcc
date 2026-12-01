// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'movl'
// rcc rejects this asm block: MOVL is the VAX's.
int main() {
#if defined(__PDP11__)
    asm {
        movl r0,r1
    }
#endif
    return 0;
}
