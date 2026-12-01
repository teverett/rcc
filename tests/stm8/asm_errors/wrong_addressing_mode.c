// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: cpw has no such addressing mode
// rcc rejects this asm block: PM0044 p.96: CPW Y,(shortoff,SP) is not implemented.
int main() {
#if defined(__STM8__)
    asm {
        nop
        cpw y,($10,sp)
        nop
    }
#endif
    return 0;
}
