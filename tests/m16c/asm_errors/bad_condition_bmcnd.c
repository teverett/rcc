// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'bmhi'
// rcc rejects this asm block: HI isn't an M16C condition.
int main() {
#if defined(__M16C__)
    asm {
        nop
        bmhi c
        nop
    }
#endif
    return 0;
}
