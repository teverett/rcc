// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: unknown instruction 'mul'
// EXPECT_ERROR_TEXT: in 'mul a, c'
// rcc rejects this asm block: there is no multiply instruction (C's * calls the software __mul32 routine).
int main() {
#if defined(__SATURN__)
    asm {
        mov a, 1
        mul a, c
    }
#endif
    return 0;
}
