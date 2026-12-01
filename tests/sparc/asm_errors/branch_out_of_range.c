// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ba' target out of 22-bit branch range
// rcc rejects this asm block: a branch beyond the 22-bit word displacement.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        ba far_1
        nop
        org 0x900000
    far_1:
    }
#endif
    return 0;
}
