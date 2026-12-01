// Alpha jmp/jsr/ret/jsr_coroutine in every operand form.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x68220000 0x68220005 0x68224000 0x68224005 0x68228000 0x68228005
// EXPECT_WORDS: 0x6822C000 0x6822C005 0x6BE20000 0x6B5B4000 0x6BFA8001 0x6B5AC001
int main() {
#if defined(__alpha__)
    asm {
        jmp t0,(t1)
        jmp t0,(t1),5
        jsr t0,(t1)
        jsr t0,(t1),5
        ret t0,(t1)
        ret t0,(t1),5
        jsr_coroutine t0,(t1)
        jsr_coroutine t0,(t1),5
        jmp (t1)
        jsr (t12)
        ret
        jsr_coroutine
    }
#endif
    return 0;
}
