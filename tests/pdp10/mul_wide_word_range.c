// EXPECT: 1
//
// `int` is one 36-bit word here, so 100000*100000 (10,000,000,000) fits without overflow. MUL
// leaves the single-length product in AC+1, which genMul() copies back to AC1; IDIV must recover
// the factors.
int main() {
    int a;
    int b;
    int product;
    a = 100000;
    b = 100000;
    product = a * b;
    if (product != 10000000000) return 0;
    if (product / a != b) return 0;
    if (product % b != 0) return 0;
    if ((product + 1) % b != 1) return 0;
    return 1;
}
