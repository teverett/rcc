// EXPECT: 1
// An integer constant too big for a 16-bit int is a `long`, but converting it to int/unsigned
// int keeps its low 16 bits rather than failing to compile.
int main() {
    unsigned int a = 65535;
    unsigned int b = 40000;
    a = a + 1;
    return a == 0 && b == 40000u && (int)b < 0;
}
