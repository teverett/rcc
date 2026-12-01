// A signed `/` seeds Y with the dividend's sign bits (sra, then wr %o2,%g0,%y) and, since WRY is
// a delayed write whose new value the next three instructions may not see, puts three nops
// between it and the sdiv that reads Y.
// EXPECT_WORDS: 0x953A601F 0x81828000 0x01000000 0x01000000 0x01000000 0x907A4008
int a = -100;
int b = 7;
int main() {
    return a / b;
}
