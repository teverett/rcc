// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: is defined more than once
// rcc rejects this asm block: The label is defined twice.
int main() {
#if defined(__PDP11__)
    asm {
g_dup: nop
g_dup: nop
    }
#endif
    return 0;
}
