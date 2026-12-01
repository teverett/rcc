// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mov m, m' isn't valid - that opcode (0x76) is HLT
// rcc rejects this asm block: MOV M,M's encoding is HLT.
int main() {
#if defined(__8080__)
    asm {
        nop
        mov m, m
        nop
    }
#endif
    return 0;
}
