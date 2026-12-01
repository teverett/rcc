// EXPECT: 42
// Locals more than 128 bytes below FB, beyond dsp:8[FB]'s reach, are addressed through A1.
int main() {
    int big[100];
    int x = 40;
    long y = 2;
    int i;
    for (i = 0; i < 100; i++) big[i] = i;
    if (big[99] != 99) return 1;
    return x + (int)y + big[0];
}
