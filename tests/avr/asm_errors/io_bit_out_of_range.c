// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'sbi': I/O address out of range 0..31
// rcc rejects this asm block: sbi/cbi reach only the low 32 I/O registers.
int main() {
#if defined(__AVR__)
    asm {
        nop
        sbi 32, 0
        nop
    }
#endif
    return 0;
}
