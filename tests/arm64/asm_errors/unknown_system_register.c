// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown system register 'foo_el1' in 'mrs x0, foo_el1'
// rcc rejects this asm block: foo_el1 isn't a system register.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        mrs x0, foo_el1
        nop
main_done:
    }
#endif
    return 0;
}
