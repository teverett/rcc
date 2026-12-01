// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: extraneous input '!' expecting NEWLINE in 'ldr r0, [r1]!'
// rcc rejects this asm block: UAL's '!' writeback is spelled 'wb' here.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        ldr r0, [r1]!
        nop
    }
#endif
    return 0;
}
