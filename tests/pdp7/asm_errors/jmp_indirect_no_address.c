// jmp i without an address.
// EXPECT_ERROR: 'jmp' needs an address operand
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        jmp i
    }
#endif
    return 0;
}
