// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: invalid indirect operand '@r2'
// EXPECT_ERROR_TEXT: in 'movx a, @r2'
// rcc rejects this asm block: only R0 and R1 can be used indirectly.
int main() {
#if defined(__MCS51__)
    asm {
        nop
        movx a, @r2
        nop
    }
#endif
    return 0;
}
