// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'stf' needs a program flag number 1-7
// rcc rejects this asm block: stf needs a flag number.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        stf
        hlt
    }
#endif
    return 0;
}
