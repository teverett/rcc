// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'lax'
// rcc rejects this asm block: LAX is an NMOS undocumented opcode, not a W65C02S instruction.
int main() {
#if defined(__65C02__)
    asm {
        nop
        lax 0x12
        nop
    }
#endif
    return 0;
}
