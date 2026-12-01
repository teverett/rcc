// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: must be an integer register
// rcc rejects this asm block: register number 32.
int main() {
#if defined(__alpha__)
    asm {
        nop
        bis $32,t1,t2
        nop
    }
#endif
    return 0;
}
