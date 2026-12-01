// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: undefined symbol 'ax'
// rcc rejects this asm block: an x86 move; STM8 MOV only copies memory, so 'ax' is an undefined address.
int main() {
#if defined(__STM8__)
    asm {
        nop
        mov ax,1
        nop
    }
#endif
    return 0;
}
