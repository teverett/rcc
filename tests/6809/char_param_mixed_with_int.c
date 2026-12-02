// EXPECT: 307
// char parameters on either side of an int parameter, and the address of a char parameter.
int f(char a, int b, char c) {
    char *p;
    p = &c;
    return a + b + *p;
}
int main() {
    return f(2, 300, 5);
}
