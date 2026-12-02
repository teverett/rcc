// EXPECT: 1
// Argument counts, mixed-width arguments, return values of each width, recursion, and an
// indirect call through a computed address (ir::ExprKind::CallPtr - hard-restricted to zero
// arguments and an int return in this C subset, see docs/pascal-language.md's own note on why;
// W65816Codegen.cpp's CallPtr case uses the same "jsr Lt; bra Ldone; Lt: jmp (ptr)" trampoline
// M6502Codegen.cpp/M65C02Codegen.cpp use, since the 65816 has no indirect JSR either). Exercises
// the software call-frame sp/fp mechanism (see W65816Codegen.h) throughout.
int fib(int n) {
    if (n < 2) return n;
    return fib(n - 1) + fib(n - 2);
}

long add5(char a, int b, long c, unsigned int d, unsigned char e) {
    return (long)a + (long)b + c + (long)d + (long)e;
}

int seven() { return 7; }
int thirteen() { return 13; }

int table[2] = { seven, thirteen };

int main() {
    if (fib(10) != 55) return 0;
    if (add5((char)1, 2, 300000L, 4u, (unsigned char)5) != 300012L) return 0;
    if ((table[0])() != 7) return 0;
    if ((table[1])() != 13) return 0;

    return 1;
}
