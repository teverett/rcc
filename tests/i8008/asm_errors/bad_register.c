// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov': 'x' isn't a register (a/b/c/d/e/h/l/m)
// rcc rejects this asm block: x isn't a register.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mov a, x
        hlt
    }
#endif
    return 0;
}
