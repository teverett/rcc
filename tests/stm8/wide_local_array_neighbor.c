// EXPECT: 1
// A local `long long` declared before a local array keeps all eight bytes when the array is
// initialized and summed.
int main() {
    long long big = 0x0102030405060708;
    long t[2] = {65536, 70000};
    long s = t[0] + t[1];
    if (s != 135536) return 0;
    if (big != 0x0102030405060708) return 0;
    big = -1;
    if (t[0] != 65536 || t[1] != 70000) return 0;
    return 1;
}
