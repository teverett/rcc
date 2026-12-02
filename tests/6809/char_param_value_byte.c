// EXPECT: 61
// A char parameter is pushed as a 16-bit word; the callee must read its value byte.
char id(char x) {
    return x;
}
unsigned char low(unsigned char x) {
    return x;
}
int main() {
    if (id(-3) != -3) return 1;
    if (low(200) != 200) return 2;
    return id(61);
}
