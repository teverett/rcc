// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: needs a .w pointer
// rcc rejects this asm block: .e pointers are only for LDF/CALLF/JPF.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ld a,[$1234.e]
        nop
    }
#endif
    return 0;
}
