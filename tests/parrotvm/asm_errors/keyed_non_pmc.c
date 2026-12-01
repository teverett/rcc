// EXPECT_ERROR: only a PMC register can be indexed with a key
// EXPECT_ERROR_LINE: 5
// Only a PMC aggregate takes a key.
int main() {
    asm { set $I0, $I1[0] }
    return 0;
}
