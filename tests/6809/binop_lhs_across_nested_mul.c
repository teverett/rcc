// EXPECT: 49
// A binary operator's left operand must survive evaluating a right operand that itself
// multiplies, divides and shifts (which use the backend's scratch cells).
int main() {
    int a;
    int b;
    int c;
    a = 5;
    b = 6;
    c = 7;
    return a + b * c + (c << 1) / b - (a & (b * 3)) + (c == b + 1) * 0;
}
