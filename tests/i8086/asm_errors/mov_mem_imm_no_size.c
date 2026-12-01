// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: needs an operand size
// TARGET: 8086
// rcc rejects this asm block (mov mem,imm no size).
int main() {
#if defined(__8086__)
    asm {
        nop
        mov [bx], 5
    }
#endif
    return 0;
}
