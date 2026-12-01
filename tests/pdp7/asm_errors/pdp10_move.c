// PDP-10 move with an accumulator operand.
// EXPECT_ERROR: comma-separated
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        move 1, 0100
    }
#endif
    return 0;
}
