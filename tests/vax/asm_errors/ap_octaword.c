// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs four registers starting at r11 or below
// rcc rejects this asm block: an octaword in AP would need AP, FP, SP and PC.
int main() {
#if defined(__VAX__)
    asm {
        movo ap,r0
    }
#endif
    return 0;
}
