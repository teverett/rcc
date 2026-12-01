// EXPECT: 1
// A `long` shift whose count is itself an expression using wide scratch cells: the value being
// shifted must survive evaluating the count.
long v = 3;
long one = 1;
long long w = 0x100000000;
int main() {
    long r = v << (int)(one + 3);
    if (r != 48) return 0;
    long long s = w >> (int)(one + one);
    if (s != 0x40000000LL) return 0;
    return 1;
}
