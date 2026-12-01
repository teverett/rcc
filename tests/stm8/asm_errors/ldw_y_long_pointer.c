// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: ldw has no such addressing mode
// rcc rejects this asm block: PM0044 p.118: LDW Y,[longptr.w] is not implemented.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ldw y,[$1234.w]
        nop
    }
#endif
    return 0;
}
