// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'tad'
// rcc rejects this asm block: TAD is the PDP-8's.
int main() {
#if defined(__PDP11__)
    asm {
        tad 100
    }
#endif
    return 0;
}
