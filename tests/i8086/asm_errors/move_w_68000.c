// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unsupported instruction 'move.w'
// TARGET: 8086
// rcc rejects this asm block (move.w 68000).
int main() {
#if defined(__8086__)
    asm {
        nop
        move.w d0, d1
    }
#endif
    return 0;
}
