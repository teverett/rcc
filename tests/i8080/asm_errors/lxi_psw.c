// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lxi': 'psw' isn't a register pair it accepts (b/d/h/sp)
// rcc rejects this asm block: LXI's fourth pair is SP, not PSW.
int main() {
#if defined(__8080__)
    asm {
        nop
        lxi psw, 0
        nop
    }
#endif
    return 0;
}
