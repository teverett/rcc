// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: 'jsr' can't use (An)+ ('(a1)+') as its target
// rcc rejects this asm block: JSR needs a control addressing mode.
int main() {
#ifdef __MC68328__
    asm {
        jsr (a1)+
    }
#endif
    return 0;
}
