// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'movx' moves between 'a' and external memory at @dptr, @r0 or @r1 only
// EXPECT_ERROR_TEXT: in 'movx a, 0x30'
// rcc rejects this asm block: external RAM is only reachable indirectly; a direct address is internal RAM.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        movx a, 0x30
        nop
    }
#endif
    return 0;
}
