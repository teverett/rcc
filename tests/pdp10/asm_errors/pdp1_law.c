// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'law'
// rcc rejects this asm block: LAW is the PDP-1's load-accumulator-with.
int main() {
#if defined(__PDP10__)
    asm {
        law 5
    }
#endif
    return 0;
}
