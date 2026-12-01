// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs a 20-bit register pair
// rcc rejects this asm block: JMPI.A takes R2R0, R3R1 or A1A0.
int main() {
#if defined(__M16C__)
    asm {
        nop
        jmpi.a r0
        nop
    }
#endif
    return 0;
}
