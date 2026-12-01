// EXPECT: -123456
// main's return value is left in r3, the value the halt loop exposes as the exit status, even
// when it is negative and needs more than 16 bits.
int compute(int a) {
    return a * -1000 - 456;
}

int main() {
    return compute(123);
}
