// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov': 'x' isn't a register (a/b/c/d/e/h/l/m)
// rcc rejects this asm block: x isn't a register.
int main() {
#if defined(__8080__)
    asm {
        nop
        mov a, x
        nop
    }
#endif
    return 0;
}
