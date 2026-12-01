// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: needs a label
// rcc rejects this asm block: A branch target is an address.
int main() {
#if defined(__PDP11__)
    asm {
        bne r1
    }
#endif
    return 0;
}
