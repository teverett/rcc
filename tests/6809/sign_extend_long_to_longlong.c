// EXPECT: 2
// Widening a negative long to long long sign-extends through both new words.
int main() {
    long l;
    long long w;
    int result;
    result = 0;
    l = -100000;
    w = l;
    if (w == -100000) result = result + 1;
    if (w < 0) result = result + 1;
    return result;
}
