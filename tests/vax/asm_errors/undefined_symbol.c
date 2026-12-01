// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: undefined symbol 'nowhere'
// rcc rejects this asm block: nowhere isn't defined.
int main() {
#if defined(__VAX__)
    asm {
        movl nowhere,r0
    }
#endif
    return 0;
}
