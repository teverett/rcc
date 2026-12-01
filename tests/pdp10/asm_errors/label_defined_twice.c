// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: label 'dup' is defined twice
// rcc rejects this asm block: A label can be defined only once.
int main() {
#if defined(__PDP10__)
    asm {
        dup: movei 1,1
        dup: movei 1,2
    }
#endif
    return 0;
}
