// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: instruction at odd address
// rcc rejects this asm block: an instruction must start at an even address.
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        dc.b 1
        nop
    }
#endif
    return 0;
}
