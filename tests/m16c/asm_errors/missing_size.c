// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov' needs a size suffix (.b/.w)
// rcc rejects this asm block: MOV needs .b or .w.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov 1,r0
        nop
    }
#endif
    return 0;
}
