// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 68010
// rcc rejects this asm block: MOVE from CCR was added by the 68010.
int main() {
#ifdef __MC68328__
    asm {
        move.w ccr,d1
    }
#endif
    return 0;
}
