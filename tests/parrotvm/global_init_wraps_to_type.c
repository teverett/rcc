// EXPECT: 1
// A global's initial value is wrapped to its type, the same as a stored value.
unsigned int u = -1;
unsigned char c = 300;
signed char s = 200;
unsigned int arr[2] = {-1, 4294967297};

int main() {
    long long w = u;
    if (w != 4294967295LL) return 0;
    if (c != 44) return 0;
    if (s != -56) return 0;
    if (arr[0] != 4294967295u || arr[1] != 1u) return 0;
    return 1;
}
