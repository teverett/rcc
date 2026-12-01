// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: offset 4097 is out of range: 'ldr' takes a multiple of 8 in 0..32760, or -256..255 in 'ldr x0, [x1+4097]'
// rcc rejects this asm block: 4097 fits neither the scaled 12-bit nor the unscaled 9-bit offset.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldr x0, [x1+4097]
        nop
main_done:
    }
#endif
    return 0;
}
