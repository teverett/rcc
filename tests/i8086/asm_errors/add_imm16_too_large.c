// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: doesn't fit in 16 bits
// TARGET: 8086
// rcc rejects this asm block (add imm16 too large).
int main() {
#if defined(__8086__)
    asm {
        nop
        add bx, 0x10000
    }
#endif
    return 0;
}
