// EXPECT: 1
int add(int a, int b) { return a + b; }
int main() {
    int (*fp)(int, int);
    fp = &add;
    return (fp)(3, 4) == 7;
}