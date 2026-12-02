// EXPECT: 42
// Every integer width/signedness used in one expression: char, short, int, long, unsigned
// variants, mixed arithmetic and conversion. Exercises the 65816 backend's native 16-bit `int`
// path and its byte-narrowing (char) path together. Every check stays within its type's own
// range except the two explicitly marked ones, which test well-defined unsigned wraparound -
// signed overflow is undefined in C, so this avoids it everywhere else.
int main() {
    char c = 100;
    unsigned char uc = 250;
    short s = 10000;
    unsigned short us = 60000;
    long l = 1000000L;
    unsigned long ul = 4000000000UL;
    int result = 0;

    if (c + 20 != 120) return -1;                  // signed char arithmetic, widened to int
    if ((unsigned char)(uc + 10) != 4) return -2;  // wraps 250+10=260 -> 4 (mod 256)
    if (s + 3000 != 13000) return -3;
    if ((unsigned short)(us + 10000) != 4464) return -4;  // 70000 mod 65536
    if (l + 500000L != 1500000L) return -5;
    if (ul - 1000000000UL != 3000000000UL) return -6;

    // Regression check for a real bug found while porting this backend: genConvert()'s
    // narrow-to-wide zero-extension path (`int`/`unsigned int` -> `long`/`long long`) assumed
    // the accumulator still held the zero/sign-extension fill byte right after `stz dx` - but
    // STZ stores a constant zero to memory, it never loads anything into the accumulator, so
    // every word above the low one got the *original* unconverted value instead of the fill.
    {
        unsigned int ui = 4u;
        long widened_unsigned = (long)ui;
        if (widened_unsigned != 4L) return -7;               // high word must be 0, not 4 again
        int si = -4;
        long widened_signed = (long)si;
        if (widened_signed != -4L) return -8;                // high word must be all-1s, sign-extended
    }

    result = 42;
    return result;
}
