// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'tad'
// rcc rejects this asm block: tad is the PDP-8's add.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        tad 0100
        hlt
    }
#endif
    return 0;
}
