// EXPECT: 1
// Second case of the same regression as compound_div_narrow_target_negative_rhs.c: a backend
// that picks signed-vs-unsigned division from the IR node's own (storage) type alone, rather
// than the real usual-arithmetic-conversion common type, gets `i /= 2u` wrong too - C's usual
// arithmetic conversions make the whole operation unsigned once either operand is
// `unsigned int` (equal rank beats signed), regardless of `int`'s own width on this target, so
// this checks the compound result against the same division computed as an ordinary (already
// correct) binary expression instead of hardcoding a width-specific magic number.
int main() {
    int i = -6;
    int expected = (unsigned int)-6 / 2u;
    i /= 2u;
    return i == expected;
}
