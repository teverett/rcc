// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'mov'
// rcc rejects this asm block: an ARM instruction.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        mov r3,r4
        nop
    Pdone:
    }
#endif
    return 0;
}
