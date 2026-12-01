// EXPECT_ERROR: unknown Parrot op 'frobnicate'
// EXPECT_ERROR_LINE: 6
// An op name Parrot does not have.
int main() {
    asm {
        frobnicate $I0
    }
    return 0;
}
