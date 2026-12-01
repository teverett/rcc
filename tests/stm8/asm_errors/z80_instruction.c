// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'ldir'
// rcc rejects this asm block: a Z80 block move.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ldir
        nop
    }
#endif
    return 0;
}
