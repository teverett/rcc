// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: out of range
// rcc rejects this asm block: d8(An,Xn) is a signed 8-bit displacement.
int main() {
#ifdef __MC68328__
    asm {
        move.l -200(a1,d2.w),d0
    }
#endif
    return 0;
}
