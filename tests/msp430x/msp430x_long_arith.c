// `long` add/sub through a real function call, exercising this backend's own multi-word
// stack layout (see Msp430xCodegen.h's own class comment on `genWideAdd()`). `*`/`/` on
// `long`/`long long` aren't supported on this target (see docs/known-bugs.md), so only
// add/sub are exercised at this width here.
// EXPECT: 0

long add_l(long a, long b) { return a + b; }
long sub_l(long a, long b) { return a - b; }

int main() {
    long a = add_l(1000000L, 2345678L);  // 3345678
    long b = sub_l(a, 345678L);          // 3000000
    long c = sub_l(-1000000L, 234L);     // -1000234
    long d = add_l(c, 1000234L);         // 0

    long result = (a - 3345678L) + (b - 3000000L) + d;
    return (int)result;
}
