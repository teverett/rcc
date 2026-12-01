// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'jmp' needs an address operand
// rcc rejects this asm block: jmp i still needs an address.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        jmp i
        hlt
    }
#endif
    return 0;
}
