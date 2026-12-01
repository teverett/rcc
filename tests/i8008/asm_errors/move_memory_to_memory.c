// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov m, m' isn't valid - that opcode (0xff) is HLT, not a move
// rcc rejects this asm block: mov m, m would be 0xff, which is HLT.
int main() {
#if defined(__8008__)
    asm {
        hlt
        mov m, m
        hlt
    }
#endif
    return 0;
}
