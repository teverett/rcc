// Conversions across every width this backend supports (char/int/long/long long,
// signed/unsigned), exercising genConvert()'s sign/zero-extension and truncation paths and
// loadOperand()'s own `.B` zero-extend-then-SXT fixup for a signed `char`.
// EXPECT: 0

int main() {
    signed char sc = -5;
    unsigned char uc = 250;
    int si = sc;             // -5 (sign-extended)
    int ui = uc;              // 250 (zero-extended)
    long sl = si;             // -5
    long ul = ui;             // 250
    long long sll = sl;        // -5
    long long ull = ul;        // 250

    char back1 = (char)300;   // truncates to 300 & 0xFF = 44
    int back2 = (int)sll;     // -5
    long back3 = (long)ull;   // 250

    int fail = 0;
    if (si != -5) fail |= 1;
    if (ui != 250) fail |= 2;
    if (sl != -5L) fail |= 4;
    if (ul != 250L) fail |= 8;
    if (sll != -5LL) fail |= 16;
    if (ull != 250LL) fail |= 32;
    if (back1 != 44) fail |= 64;
    if (back2 != -5) fail |= 128;
    if (back3 != 250L) fail |= 256;

    // Widen then narrow a long long down to int, verifying only the low word survives.
    long long wide = 0x1000000005LL;
    int narrowed = (int)wide;  // low 16 bits of 0x...0005 = 5
    if (narrowed != 5) fail |= 512;

    return fail;
}
