// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'jms'
// rcc rejects this asm block: jms is the PDP-7's subroutine call; the PDP-1 uses jsp/jda/cal.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        jms 0100
        hlt
    }
#endif
    return 0;
}
