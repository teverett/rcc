// EXPECT: 1
// Signed vs. unsigned ordering comparisons at the type-limit boundaries where they disagree -
// exercises emitLessCompare()'s/emitWideLessCompare()'s BVC/overflow-fixup idiom (the standard
// 6502-family compare-via-subtraction correction, also used by every other backend here) and
// its wide (32-bit) counterpart.
int main() {
    int neg = -1;
    unsigned int uneg = (unsigned int)neg;  // 0xFFFF
    int minint = -32768;
    int maxint = 32767;
    long neglong = -1L;
    unsigned long uneglong = (unsigned long)neglong;  // 0xFFFFFFFF

    if (!(neg < 0)) return 0;
    if (!(uneg > 0)) return 0;             // the same bit pattern, opposite ordering unsigned
    if (!(minint < maxint)) return 0;
    if (!((unsigned int)minint > (unsigned int)maxint)) return 0;
    if (!(neglong < 0L)) return 0;
    if (!(uneglong > 0UL)) return 0;
    if (neg >= 0) return 0;
    if (maxint <= minint) return 0;
    if ((unsigned int)0 >= uneg) return 0;

    return 1;
}
