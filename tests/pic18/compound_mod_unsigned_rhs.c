// EXPECT: 1
// `i %= 4u` takes the unsigned remainder: 65529u % 4u.
int main() {
    int i = -7;
    i %= 4u;
    return i;
}
