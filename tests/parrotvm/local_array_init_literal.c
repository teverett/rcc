// EXPECT: 60
// A local array initializer stores every element, the first one included.
int main() {
    int a[3] = {10, 20, 30};
    return a[0] + a[1] + a[2];
}
