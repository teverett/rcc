// EXPECT: 1
// `>>` of a negative int copies the sign bit in (arithmetic shift), like rcc's other targets.
int main() {
    int a = -16;
    int b = -1;
    int c = -32768;
    return (a >> 2) == -4 && (b >> 15) == -1 && (c >> 14) == -2 && (a >> 0) == -16;
}
