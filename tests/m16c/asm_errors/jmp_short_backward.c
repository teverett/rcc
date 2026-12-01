// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: jmp.s distance -1 is out of range (2..9)
// rcc rejects this asm block: JMP.S only jumps 2 to 9 bytes forward.
int main() {
#if defined(__M16C__)
    asm {
        Lb: nop
        jmp.s Lb
        nop
    }
#endif
    return 0;
}
