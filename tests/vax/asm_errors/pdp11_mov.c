// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: unknown instruction 'mov'
// rcc rejects this asm block: MOV is the PDP-11's move; the VAX spells it MOVB/MOVW/MOVL/MOVQ/MOVO.
int main() {
#if defined(__VAX__)
    asm {
        mov r1,r2
    }
#endif
    return 0;
}
