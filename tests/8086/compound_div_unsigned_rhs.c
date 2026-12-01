// EXPECT: 32765
// `i /= 2u` divides unsigned (C converts i to unsigned int): 65530u / 2u.
int main() {
    int i = -6;
    i /= 2u;
    return i;
}
