// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ldr' writes back to base register x1, which is also the transfer register (unpredictable) in 'ldr x1, wb [x1+8]'
// rcc rejects this asm block: writing back to the loaded register is unpredictable.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        ldr x1, wb [x1+8]
        nop
main_done:
    }
#endif
    return 0;
}
