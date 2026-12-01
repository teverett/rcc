// sync/eieio/isync/sc/nop and the cache-management instructions.
// Assembled through an asm block; the linked image must contain these big-endian instruction
// words in order (expected values from tests/isa/powerpc.txt).
// EXPECT_WORDS: 0x7C0004AC 0x7C0006AC 0x4C00012C 0x44000002 0x60000000 0x7C0320AC 0x7C00F8AC 0x7C03206C
// EXPECT_WORDS: 0x7C00F86C 0x7C03222C 0x7C00FA2C 0x7C0321EC 0x7C00F9EC 0x7C0327EC 0x7C00FFEC 0x7C0327AC
// EXPECT_WORDS: 0x7C00FFAC 0x7C0325EC
int main() {
#if defined(__POWERPC__)
    asm {
        sync
        eieio
        isync
        sc
        nop
        dcbf r3,r4
        dcbf r0,r31
        dcbst r3,r4
        dcbst r0,r31
        dcbt r3,r4
        dcbt r0,r31
        dcbtst r3,r4
        dcbtst r0,r31
        dcbz r3,r4
        dcbz r0,r31
        icbi r3,r4
        icbi r0,r31
        dcba r3,r4
    }
#endif
    return 0;
}
