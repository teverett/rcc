// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'r16'
// rcc rejects this asm block: there is no r16.
int main() {
#if defined(__VAX__)
    asm {
        movl r16,r0
    }
#endif
    return 0;
}
