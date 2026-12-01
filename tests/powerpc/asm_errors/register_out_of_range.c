// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown register 'r32'
// rcc rejects this asm block: a GPR number past r31.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        add r3,r4,r32
        nop
    Pdone:
    }
#endif
    return 0;
}
