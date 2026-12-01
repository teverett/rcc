// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'move' can't use d16(PC) ('8(pc)') as its destination
// rcc rejects this asm block: a PC-relative operand isn't alterable.
int main() {
#ifdef __MC68328__
    asm {
        move.w d0,8(pc)
    }
#endif
    return 0;
}
