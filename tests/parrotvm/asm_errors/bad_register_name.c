// EXPECT_ERROR: '$X0' is not a valid register name
// EXPECT_ERROR_LINE: 5
// Parrot registers are $I, $N, $S or $P.
int main() {
    asm { set $X0, 1 }
    return 0;
}
