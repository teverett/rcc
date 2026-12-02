// EXPECT: 1
// `long` comparisons exercise emitWideCompareStep()'s two shapes: the lowest word decides the
// whole comparison from its own borrow alone, but every higher word must first check whether
// it's exactly equal to the other operand's (continuing to the next lower word if so) before
// trusting its own borrow - see SM83Codegen.h's own header comment on why that borrow has to be
// captured into a byte before the equality test's `or` clobbers it. These cases all have equal
// high words and differ only in the low word, so every one of them exercises that "continue"
// path, with both positive and negative operands (the sign-bit-flip bias trick on the top word).
long a = 100000;
long b = 100001;
long c = -100001;
long d = -100000;

int main() {
    int ok;
    ok = 1;
    ok = ok && (a < b);
    ok = ok && !(b < a);
    ok = ok && (a <= a);
    ok = ok && (c < d);
    ok = ok && !(d < c);
    ok = ok && (c <= c);
    ok = ok && (c < a);
    ok = ok && (d < b);
    return ok;
}
