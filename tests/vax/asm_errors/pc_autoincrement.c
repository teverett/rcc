// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: not '(pc)+'
// rcc rejects this asm block: (PC)+ is immediate mode and needs its data, written #value.
int main() {
#if defined(__VAX__)
    asm {
        movl (pc)+,r0
    }
#endif
    return 0;
}
