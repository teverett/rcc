// EXPECT: 1234
// A `long long` result's high word survives the caller releasing two `long long` arguments
// (four pushed words) and is then used in further 64-bit arithmetic.
long long combine(long long hi, long long lo) {
    return (hi << 32) + lo;
}

int main() {
    long long v = combine(1000, 7);
    long long w = combine(234, 9);
    return (int)((v >> 32) + (w >> 32));
}
