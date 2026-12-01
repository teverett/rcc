// An unsigned `%` clears Y (wr %g0,%g0,%y), waits out WRY's three-instruction delay, then
// divides with udiv and multiplies back with umul.
// EXPECT_WORDS: 0x81800000 0x01000000 0x01000000 0x01000000 0x94724008 0x94528008
unsigned a = 100;
unsigned b = 7;
int main() {
    return a % b;
}
