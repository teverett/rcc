// EXPECT: 1
// Comparisons with an `unsigned int` operand compare unsigned: 40000 and 65535 are large
// positive values, not negative ones.
int main() {
    unsigned int a = 40000;
    unsigned int b = 1;
    unsigned int c = 65535;
    return a > b && b < a && c >= a && !(c < b) && a <= c && (b < c) + (b <= c) + (c > b) + (c >= b) == 4;
}
