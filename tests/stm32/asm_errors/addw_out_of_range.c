// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'addw' operand 3 value 4096 is out of range 0..4095
// rcc rejects this asm block: ADDW's immediate is 12 bits.
int main() {
#if defined(__STM32__)
    asm {
        addw r0, r1, 4096
    }
#endif
    return 0;
}
