// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ld': index displacement 128 is out of range (-128..127)
// rcc rejects this asm block: an index displacement out of range.
int main() {
#if defined(__Z80__)
    asm {
        nop
        ld a, [ix+128]
        nop
    }
#endif
    return 0;
}
