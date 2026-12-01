// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'inx': 'psw' isn't a register pair it accepts (b/d/h/sp)
// rcc rejects this asm block: PSW is only a PUSH/POP operand.
int main() {
#if defined(__8080__)
    asm {
        nop
        inx psw
        nop
    }
#endif
    return 0;
}
