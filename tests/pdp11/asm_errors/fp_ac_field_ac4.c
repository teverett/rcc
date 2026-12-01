// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: can only use ac0-ac3
// rcc rejects this asm block: The FP11 AC field only reaches AC0-AC3.
int main() {
#if defined(__PDP11__)
    asm {
        ldf (r0),ac4
    }
#endif
    return 0;
}
