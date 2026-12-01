// EXPECT: 1
// Compound assignment, increment and address-of on adjacent `char` globals touch one byte each.
char x = 100;
char y = 1;
char z = 2;
int main() {
    char *p = &y;
    x += 20;
    y++;
    *p += 3;
    z--;
    if (x != 120 || y != 5 || z != 1) return 0;
    x += 20;
    if (x != -116 || y != 5) return 0;
    return 1;
}
