// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: vector-processor instruction
// rcc rejects this asm block: the VAX vector extension isn't modeled.
int main() {
#if defined(__VAX__)
    asm {
        vvaddl r1,r2,r3
    }
#endif
    return 0;
}
