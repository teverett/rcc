// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: '[...]' addressing isn't part of the pdp1 dialect
// rcc rejects this asm block: the PDP-1 has no bracketed modes.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac [0100]
        hlt
    }
#endif
    return 0;
}
