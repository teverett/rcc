// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'beq' (A64 spells a conditional branch 'b.eq') in 'beq main_done'
// rcc rejects this asm block: A64 spells a conditional branch b.eq, not beq.
int main() {
#if defined(__aarch64__)
    asm {
        nop
        beq main_done
        nop
main_done:
    }
#endif
    return 0;
}
