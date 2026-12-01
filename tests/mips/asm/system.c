// syscall, break and sync.
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0x0000000C 0x0000014C 0x03FFFFCC 0x0000000D 0x0007000D 0x03FF000D
// EXPECT_WORDS: 0x0001008D 0x0000000F
int main() {
#if defined(__R10000__)
    asm {
        syscall
        syscall 5
        syscall 0xFFFFF
        break
        break 7
        break 1023
        break 1,2
        sync
    }
#endif
    return 0;
}
