// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'lmq'
// rcc rejects this asm block: lmq is a PDP-7 EAE instruction.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lmq
        hlt
    }
#endif
    return 0;
}
