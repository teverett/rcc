// EXPECT_ERROR: only 'moarvm_say(char*)' is supported as an extern call
// EXPECT_ERROR_LINE: 6
// There is no runtime library to link an extern function from.
extern int putchar(int c);
int main() {
    putchar(65);
    return 0;
}
