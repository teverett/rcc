// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'jr' in the delay slot of 'jal'
// rcc rejects this asm block: jr in jal's delay slot.
int x;
int main() {
#if defined(__R10000__)
    asm {
        jal ds_f
        jr ra
ds_f:
        nop
    }
#endif
    return 0;
}
