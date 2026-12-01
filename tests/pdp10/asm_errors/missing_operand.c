// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'move' needs an operand
// rcc rejects this asm block: MOVE needs at least E.
int main() {
#if defined(__PDP10__)
    asm {
        move
    }
#endif
    return 0;
}
