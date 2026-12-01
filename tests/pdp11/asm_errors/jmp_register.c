// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can't jump to a register
// rcc rejects this asm block: JMP's register mode is an illegal instruction.
int main() {
#if defined(__PDP11__)
    asm {
        jmp r1
    }
#endif
    return 0;
}
