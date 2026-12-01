// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs a .e pointer
// rcc rejects this asm block: LDF reads through an extended pointer.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ldf a,[$1234.w]
        nop
    }
#endif
    return 0;
}
