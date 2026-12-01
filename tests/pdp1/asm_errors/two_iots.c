// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'rpa' can't combine with 'tyo'
// rcc rejects this asm block: one IOT device per instruction.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        tyo rpa
        hlt
    }
#endif
    return 0;
}
