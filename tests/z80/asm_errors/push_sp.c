// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'push' has no form with these operands (valid: bc, de, hl, af, ix, iy)
// rcc rejects this asm block: PUSH of a pair PUSH doesn't take.
int main() {
#if defined(__Z80__)
    asm {
        nop
        push sp
        nop
    }
#endif
    return 0;
}
