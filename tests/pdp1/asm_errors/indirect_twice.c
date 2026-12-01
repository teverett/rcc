// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'i' appears twice
// rcc rejects this asm block: one instruction has one indirect bit.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac i i 0100
        hlt
    }
#endif
    return 0;
}
