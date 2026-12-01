// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'in': I/O address out of range 0..63
// rcc rejects this asm block: in/out reach only the 64 I/O registers.
int main() {
#if defined(__AVR__)
    asm {
        nop
        in r0, 64
        nop
    }
#endif
    return 0;
}
