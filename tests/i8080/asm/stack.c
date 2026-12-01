// 8080 PUSH/POP on B/D/H/PSW, XTHL, SPHL, PCHL.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/i8080.txt).
// EXPECT_BYTES: 0xC5 0xC1 0xD5 0xD1 0xE5 0xE1 0xF5 0xF1 0xE3 0xF9 0xE9 0xF5
int main() {
#if defined(__8080__)
    asm {
        push b
        pop b
        push d
        pop d
        push h
        pop h
        push psw
        pop psw
        xthl
        sphl
        pchl
        PUSH PSW
    }
#endif
    return 0;
}
