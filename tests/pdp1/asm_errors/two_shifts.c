// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rar' can't combine with 'ral'
// rcc rejects this asm block: one shift per instruction.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        ral 1 rar 1
        hlt
    }
#endif
    return 0;
}
