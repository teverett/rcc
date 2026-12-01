// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: a register has no address
// rcc rejects this asm block: JMP takes an address operand.
int main() {
#if defined(__VAX__)
    asm {
        jmp r2
    }
#endif
    return 0;
}
