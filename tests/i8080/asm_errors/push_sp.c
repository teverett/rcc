// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'push': 'sp' isn't a register pair it accepts (b/d/h/psw)
// rcc rejects this asm block: PUSH/POP's fourth pair is PSW, not SP.
int main() {
#if defined(__8080__)
    asm {
        nop
        push sp
        nop
    }
#endif
    return 0;
}
