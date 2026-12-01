// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'lchex' is a real HP Saturn instruction
// EXPECT_ERROR_TEXT: in 'lchex 9876'
// rcc rejects this asm block: real HP Saturn nibble code isn't modeled; only this target's own dialect is.
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        lchex 9876
    }
#endif
    return 0;
}
