// EXPECT_ERROR: a key cannot be a float ('1.5')
// EXPECT_ERROR_LINE: 5
// A key indexes with an integer, string or PMC.
int main() {
    asm { set $I0, mem[1.5] }
    return 0;
}
