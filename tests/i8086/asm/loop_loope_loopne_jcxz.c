// Loop loope loopne jcxz.
// Assembled through an asm block; the linked image must contain these bytes in order
// (expected values from tests/isa/x86_8086.txt).
// EXPECT_BYTES: 0x90 0xE2 0xFD 0x90 0xE1 0xFD 0x90 0xE1 0xFD 0x90 0xE0 0xFD 0x90 0xE0 0xFD 0x90 0xE3 0xFD
int main() {
#if defined(__8086__)
    asm {
        L545:
        nop
        loop L545
        L546:
        nop
        loope L546
        L547:
        nop
        loopz L547
        L548:
        nop
        loopne L548
        L549:
        nop
        loopnz L549
        L550:
        nop
        jcxz L550
    }
#endif
    return 0;
}
