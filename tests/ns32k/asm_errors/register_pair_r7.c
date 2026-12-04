// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs r0-r6
// rcc rejects this asm block: MEI's destination register pair can't start at r7.
int main() {
#if defined(__NS32K__)
    asm {
        meid r0, r7
    }
#endif
    return 0;
}
