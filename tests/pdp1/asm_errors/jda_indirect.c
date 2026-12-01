// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: already has the indirect bit set
// rcc rejects this asm block: jda's indirect bit is part of its opcode.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        jda i 0100
        hlt
    }
#endif
    return 0;
}
