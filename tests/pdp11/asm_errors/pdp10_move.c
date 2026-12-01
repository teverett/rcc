// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'move'
// rcc rejects this asm block: MOVE is the PDP-10's.
int main() {
#if defined(__PDP11__)
    asm {
        move 1,2
    }
#endif
    return 0;
}
