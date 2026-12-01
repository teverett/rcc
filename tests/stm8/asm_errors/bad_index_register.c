// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: the index register must be x, y or sp
// rcc rejects this asm block: z isn't an STM8 register.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,($10,z)
        nop
    }
#endif
    return 0;
}
