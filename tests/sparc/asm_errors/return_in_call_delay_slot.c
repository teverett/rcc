// EXPECT_ERROR_LINE: 9
// EXPECT_ERROR: 'retl' in the delay slot of 'call'
// rcc rejects this asm block: a return in a call's delay slot.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        call sk_1
        retl
    sk_1:
    }
#endif
    return 0;
}
