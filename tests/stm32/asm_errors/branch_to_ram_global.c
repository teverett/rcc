// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'g_counter' is a RAM address, not code in flash
// rcc rejects this asm block: a C global lives in SRAM, so it can't be a branch target.
int counter;
int main() {
#if defined(__STM32__)
    asm {
        b g_counter
    }
#endif
    return counter;
}
