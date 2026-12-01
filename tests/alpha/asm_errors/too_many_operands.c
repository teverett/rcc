// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: takes 2 operands
// rcc rejects this asm block: a load with an extra operand.
int main() {
#if defined(__alpha__)
    asm {
        nop
        ldq t0,0(t1),4
        nop
    }
#endif
    return 0;
}
