// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: the index register can't be the base register
// rcc rejects this asm block: the index register can't be the base it increments.
int main() {
#if defined(__VAX__)
    asm {
        movl (r2)+[r2],r0
    }
#endif
    return 0;
}
