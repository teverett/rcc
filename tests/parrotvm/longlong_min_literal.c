// EXPECT: 1
// The most negative long long survives as a literal (it has no positive counterpart).
long long id(long long v) { return v; }

int main() {
    long long m = id(-9223372036854775807LL - 1);
    if (m >= 0) return 0;
    if ((m >> 63) != -1) return 0;
    if (m + 9223372036854775807LL != -1) return 0;
    return 1;
}
