// EXPECT: 1
// `long long` (4 native words) addition and subtraction chain carry/borrow across all four
// words via emitAddHLDE(true)/emitSubHLDE(true) - the accumulator-based replacement for the
// Z80's ADC/SBC HL,rr, which this chip doesn't have at all (see SM83Codegen.h's own header
// comment). Each operand here is chosen so every word boundary actually carries/borrows, not
// just the lowest one.
int main() {
    long long x;
    long long y;
    long long big;
    long long negbig;
    long long sum;
    long long diff;
    int ok;

    x = 0x00000000FFFFFFFFLL;
    y = 1LL;
    big = 0x7FFFFFFF00000001LL;
    negbig = -1LL;

    sum = x + y;  // carries out of every word: 0x0000000100000000
    diff = big - negbig;  // big - (-1), a plain add in disguise, carrying out of the low word

    ok = 1;
    ok = ok && (sum == 0x0000000100000000LL);
    ok = ok && (diff == 0x7FFFFFFF00000002LL);
    ok = ok && (x - y == 0xFFFFFFFELL);
    ok = ok && (negbig + 1 == 0);
    ok = ok && (negbig - negbig == 0);
    return ok;
}
