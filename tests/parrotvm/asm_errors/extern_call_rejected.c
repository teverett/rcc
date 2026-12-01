// EXPECT_ERROR: parrotvm backend has no runtime library: 'putchar' is declared but never defined
// EXPECT_ERROR_LINE: 6
// There is no runtime library to provide an extern function.
extern int putchar(int c);
int main() {
    putchar(65);
    return 0;
}
