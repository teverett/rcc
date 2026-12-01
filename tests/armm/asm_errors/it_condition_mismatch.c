// EXPECT_ERROR_LINE: 10
// EXPECT_ERROR: condition 'eq' on 'addeq' doesn't match the IT block's 'ne'
// rcc rejects this asm block: the else slot of ITE EQ needs NE.
int main() {
#if defined(__CORTEX_M3__)
    asm {
        nop
        ite eq
        addeq r0, r1, r2
        addeq r0, r1, r2
        nop
    }
#endif
    return 0;
}
