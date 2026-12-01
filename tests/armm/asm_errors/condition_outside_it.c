// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'addeq' has a condition suffix outside an IT block
// rcc rejects this asm block: only b can be conditional outside an IT block.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        addeq r0, r1, r2
        nop
    }
#endif
    return 0;
}
