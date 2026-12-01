// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inr' takes 1 operand(s), not 2
// rcc rejects this asm block: INR takes one register.
int main() {
#if defined(__8080__)
    asm {
        nop
        inr a, b
        nop
    }
#endif
    return 0;
}
