// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs a general register
// rcc rejects this asm block: RTS names a register.
int main() {
#if defined(__PDP11__)
    asm {
        rts (r5)
    }
#endif
    return 0;
}
