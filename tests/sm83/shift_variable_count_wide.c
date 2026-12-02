// EXPECT: 1
// No variable-count shift instruction exists on this chip (same as the Z80/8080), so a
// runtime-determined shift count loops one bit at a time; this checks both narrow (int) and
// wide (long) shifts by a count that isn't known until runtime, left and right, signed and
// unsigned.
int main() {
    int n;
    long ln;
    unsigned int un;
    int ok;

    n = 3;
    ok = 1;
    ok = ok && ((1 << n) == 8);
    ok = ok && ((256 >> n) == 32);
    ok = ok && ((-256 >> n) == -32);

    un = 0xFF00u;
    ok = ok && ((un >> n) == (0xFF00u >> 3));

    ln = 1;
    ok = ok && ((ln << (n + 20)) == (1L << 23));
    ln = -1024;
    ok = ok && ((ln >> n) == -128L);

    return ok;
}
