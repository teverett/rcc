// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'mov'
// rcc rejects this asm block: MOV is the PDP-11's.
int main() {
#if defined(__PDP10__)
    asm {
        mov 1,2
    }
#endif
    return 0;
}
