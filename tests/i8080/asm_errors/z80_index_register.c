// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'push': 'ix' isn't a register pair it accepts (b/d/h/psw)
// rcc rejects this asm block: IX is a Z80 (DD-prefix) register.
int main() {
#if defined(__8080__)
    asm {
        nop
        push ix
        nop
    }
#endif
    return 0;
}
