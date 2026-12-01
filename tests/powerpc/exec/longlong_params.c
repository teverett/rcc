// EXPECT: 63
// long long arguments are pushed low word first, matching where the callee reads them, both
// alone and mixed with int and char parameters on either side.
long long pass(long long v) {
    return v;
}
long long mix(int a, long long b, char c, long long d) {
    return a + b * 2 + c + d;
}
int hi(long long v) {
    return (int)(v >> 32);
}
int lo(long long v) {
    return (int)v;
}
unsigned long long upass(unsigned long long v) {
    return v + 1;
}

int main() {
    int ok = 0;
    if (pass(0x123456789ALL) == 0x123456789ALL) ok += 1;
    if (pass(-2) == -2) ok += 2;
    if (mix(3, 0x100000000LL, -1, 0x200000005LL) == 3 + 0x200000000LL - 1 + 0x200000005LL) ok += 4;
    if (hi(0x7FFFFFFF00000001LL) == 0x7FFFFFFF && lo(0x7FFFFFFF00000001LL) == 1) ok += 8;
    if (upass(0xFFFFFFFFULL) == 0x100000000ULL) ok += 16;
    if (mix(-1, -1, 1, 1) == -1) ok += 32;
    return ok;
}
