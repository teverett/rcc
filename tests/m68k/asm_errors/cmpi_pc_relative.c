// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'cmpi' can't use d16(PC) ('8(pc)') as its destination
// rcc rejects this asm block: the 68000's CMPI can't read a PC-relative destination (that's a 68020 addition).
int main() {
#if defined(__68000__) && !defined(__MC68328__)
    asm {
        cmpi.w #1,8(pc)
    }
#endif
    return 0;
}
