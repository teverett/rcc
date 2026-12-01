// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'adds' is inside an IT block and needs the condition suffix 'eq'
// rcc rejects this asm block: instructions inside an IT block carry its condition.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        it eq
        adds r0, r1, r2
        nop
    }
#endif
    return 0;
}
