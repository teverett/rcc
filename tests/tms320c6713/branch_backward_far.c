// EXPECT: 1
//
// Backward branches out of a later fetch packet: a long loop body puts the loop's closing
// branch several fetch packets after its target.
int main() {
    int a = 0;
    int b = 0;
    int i;
    for (i = 0; i < 20; i++) {
        a = a + i;
        b = b + a * 3;
        if (b > 100000) b = b - 100000;
    }
    if (a != 190) return 0;
    if (b != 3990) return 0;
    return 1;
}
