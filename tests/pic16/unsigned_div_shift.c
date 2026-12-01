// EXPECT: 1
// `unsigned int` division, remainder and right shift treat the top bit as magnitude.
int main() {
    unsigned int a = 60000;
    unsigned int b = 7;
    unsigned int c = 0xF000;
    unsigned int d = 50000;
    d /= 3u;
    c >>= 12;
    return a / b == 8571u && a % b == 3u && (a >> 15) == 1u && c == 15u && d == 16666u;
}
