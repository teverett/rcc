// EXPECT: 1
// A 16-bit comparison where the right operand's high byte is 0xFF (signed: 0x7F before the sign
// bias) and the low bytes borrow still sees the borrow out of the high byte.
int main() {
    int a = 1;
    int b = 32767;
    int c = 0x100;
    int d = 0x7FFF;
    unsigned int e = 1;
    unsigned int f = 65535;
    return a < b && !(a >= b) && c < d && e < f && !(e > f);
}
