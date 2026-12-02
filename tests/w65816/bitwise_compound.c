// EXPECT: 1
// Bitwise operators and every compound-assignment form, including on an array element and
// through a pointer (genCompoundThroughPtr()).
int main() {
    int a = 0x0F0F;
    int b = 0x00FF;
    int arr[3];
    int *p;
    int i;

    if ((a & b) != 0x000F) return 0;
    if ((a | b) != 0x0FFF) return 0;
    if ((a ^ b) != 0x0FF0) return 0;
    if ((unsigned int)(~a) != 0xF0F0u) return 0;

    i = 5;
    i += 3;
    i -= 1;
    i *= 2;
    i /= 7;
    i <<= 3;
    i |= 1;
    if (i != 17) return 0;

    arr[0] = 10;
    arr[0] += 5;
    arr[0] *= 2;
    if (arr[0] != 30) return 0;

    p = &arr[1];
    *p = 100;
    *p -= 1;
    *p &= 0x7F;
    if (arr[1] != 99) return 0;

    return 1;
}
