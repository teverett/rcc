// EXPECT: 4
// A `long long` returned in r0:r1 from a call that pushed int arguments: releasing the argument
// words afterward must not overwrite r1, the result's high word.
long long shifted(int a) {
    long long r = a + 1;
    return r << 32;
}

int main() {
    long long v = shifted(3);
    return (int)(v >> 32);
}
