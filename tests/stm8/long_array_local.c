// EXPECT: 1
// A local `long` array initialized in its declaration stores every element at full width.
int main() {
    long t[4] = {65536, -65536, 123456, 7};
    long s = 0;
    int i;
    for (i = 0; i < 4; i++) s = s + t[i];
    if (s != 123463) return 0;
    t[3] = 100000;
    if (t[3] - t[2] != -23456) return 0;
    return 1;
}
