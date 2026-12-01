// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: out of range
// rcc rejects this asm block: d16(An) is a signed 16-bit displacement.
int main() {
#ifdef __MC68328__
    asm {
        move.l 40000(a1),d0
    }
#endif
    return 0;
}
