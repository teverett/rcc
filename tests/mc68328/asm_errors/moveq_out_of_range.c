// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: moveq value 200 out of range -128..127
// rcc rejects this asm block: MOVEQ takes a signed 8-bit value.
int main() {
#ifdef __MC68328__
    asm {
        moveq #200,d4
    }
#endif
    return 0;
}
