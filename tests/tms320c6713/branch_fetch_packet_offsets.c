// EXPECT: 1
//
// A displacement branch is relative to its 32-byte fetch packet, not to itself. The asm NOPs
// shift each loop's branches to a different slot of their fetch packets, so a branch encoded
// relative to its own address lands on the wrong instruction.
int count(int n) {
    int c = 0;
    while (n > 0) {
        c = c + 2;
        n = n - 1;
    }
    return c;
}

int main() {
    int total = 0;
    int i;
    for (i = 0; i < 3; i++) total = total + count(i);
    asm {
        nop
    }
    for (i = 0; i < 4; i++) total = total + 1;
    asm {
        nop
        nop
        nop
    }
    if (total != 10) return 0;
    if (count(7) != 14) return 0;
    return 1;
}
