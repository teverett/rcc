// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: token recognition error at: '#' in 'mov r0, #1'
// rcc rejects this asm block: UAL's '#' prefix is spelled as a bare number here.
int main() {
#if defined(__ARMV7A__)
    asm {
        nop
        mov r0, #1
        nop
    }
#endif
    return 0;
}
