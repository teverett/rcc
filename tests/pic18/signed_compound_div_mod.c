// EXPECT: -142
// `/=` and `%=` on a signed int with a negative left operand truncate toward zero.
int main() {
    int a = -100;
    int b = -100;
    a /= 7;
    b %= 7;
    return a * 10 + b;
}
