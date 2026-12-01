// EXPECT_ERROR_LINE: 7
// EXPECT_ERROR: join terms with + or -
// rcc rejects this asm block: Two address terms need + or - between them.
int main() {
#if defined(__PDP10__)
    asm {
        move 1,0100 0200
    }
#endif
    return 0;
}
