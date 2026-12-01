// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: index register 17 out of range
// rcc rejects this asm block: The [x+y] form names an index register first.
int main() {
#if defined(__PDP10__)
    asm {
        move 1,[17+2]
    }
#endif
    return 0;
}
