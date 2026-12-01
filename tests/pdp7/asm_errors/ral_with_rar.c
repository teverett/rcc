// Both rotate directions.
// EXPECT_ERROR: 'ral' and 'rar' can't combine
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        ral rar
    }
#endif
    return 0;
}
