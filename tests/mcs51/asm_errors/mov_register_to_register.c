// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'mov rn,rn' doesn't exist
// EXPECT_ERROR_TEXT: in 'mov r0, r1'
// rcc rejects this asm block: there is no register-to-register MOV.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        mov r0, r1
        nop
    }
#endif
    return 0;
}
