// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: syntax error at column 20: missing ']' at ',' in 'ldr x0, [x1, 8]'
// rcc rejects this asm block: an offset is written [xn+imm], not [xn, imm].
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldr x0, [x1, 8]
        nop
main_done:
    }
#endif
    return 0;
}
