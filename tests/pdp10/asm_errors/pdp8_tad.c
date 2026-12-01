// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'tad'
// rcc rejects this asm block: TAD is the PDP-8's two's complement add.
int main() {
#if defined(__PDP10__)
    asm {
        tad 0100
    }
#endif
    return 0;
}
