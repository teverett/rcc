// EXPECT: 63
// 32-bit products whose operands don't fit in 16 bits: the 68000's MULU.W/MULS.W only multiply
// 16x16, so each of these needs the full three-partial-product sequence.
int main() {
    long a = 100000;
    long b = -123456;
    unsigned long u = 0xFFFFu;
    int ok = 0;
    if (a * 3 + 1 == 300001) ok += 1;
    if (b * 789 == -97406784) ok += 2;
    if (65537L * 65537L == 131073L) ok += 4;
    if (u * 0x10001UL == 0xFFFFFFFFUL) ok += 8;
    if (a * a == 1410065408) ok += 16;
    if (-70000 * -3 == 210000) ok += 32;
    return ok;
}
