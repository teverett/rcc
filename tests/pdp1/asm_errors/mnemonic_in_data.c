// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: can't appear inside a data word
// rcc rejects this asm block: an instruction name can't be a data syllable.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        5 sza
        hlt
    }
#endif
    return 0;
}
