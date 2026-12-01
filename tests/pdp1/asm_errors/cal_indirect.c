// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'cal i' is 'jda'
// rcc rejects this asm block: cal requires the indirect bit to be zero.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        cal i 0100
        hlt
    }
#endif
    return 0;
}
