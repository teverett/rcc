// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: syntax error at column 20: missing ']' at ',' in 'ldr r0, [r1, 4]'
// rcc rejects this asm block: UAL's [rn, #imm] is spelled [rn+imm] here.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldr r0, [r1, 4]
        nop
    }
#endif
    return 0;
}
