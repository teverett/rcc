// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'tbz' bit number 32 is out of range 0..31 in 'tbz w0, 32, main_done'
// rcc rejects this asm block: a w register has bits 0-31.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        tbz w0, 32, main_done
        nop
main_done:
    }
#endif
    return 0;
}
