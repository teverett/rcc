// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'bbr0' needs a zero-page address and a branch target
// rcc rejects this asm block: BBRn takes a zero-page address and a branch target.
int main() {
#if defined(__65C02__)
    asm {
        bbr0 0x12
    }
#endif
    return 0;
}
