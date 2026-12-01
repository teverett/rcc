// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov.b:z' only stores 0
// rcc rejects this asm block: MOV:Z stores #0.
int main() {
#if defined(__M16C__)
    asm {
        nop
        mov.b:z 1,r0l
        nop
    }
#endif
    return 0;
}
