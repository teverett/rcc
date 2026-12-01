// EXPECT: 1
// ~0u is UINT_MAX on every target; the folded form must still compare as unsigned.
int main() {
    if (!(~0u > 1u)) return 0;
    if (~0u < 1u) return 0;
    if (!(~0u >= 65535u)) return 0;
    return 1;
}
