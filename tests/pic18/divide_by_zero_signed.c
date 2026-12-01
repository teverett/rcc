// EXPECT: 1
// Signed division by zero, including through a compound assignment, finishes with quotient -1
// (for a non-negative dividend; +1 for a negative one) and remainder equal to the dividend.
int main() {
    int a = 77;
    int b = -77;
    int z = 0;
    int c = 50;
    c /= z;
    return (a / z == -1) && (a % z == 77) && (b / z == 1) && (b % z == -77) && (c == -1);
}
