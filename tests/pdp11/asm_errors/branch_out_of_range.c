// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: target is out of range
// rcc rejects this asm block: BR reaches only -128..127 words.
int main() {
#if defined(__PDP11__)
    asm {
        br far_label
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
        dw 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
far_label:
        nop
    }
#endif
    return 0;
}
