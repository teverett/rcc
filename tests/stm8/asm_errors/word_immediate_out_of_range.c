// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: value '#70000' (70000) is out of range -32768..65535
// rcc rejects this asm block: a 16-bit immediate.
int main() {
#if defined(__STM8__)
    asm {
        nop
        ldw x,#70000
        nop
    }
#endif
    return 0;
}
