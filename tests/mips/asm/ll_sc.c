// MIPS II load-linked/store-conditional (ll/sc).
// Assembled through an asm block; the linked image must contain these big-endian
// instruction words in order (expected values from tests/isa/mips.txt).
// EXPECT_WORDS: 0xC1280008 0xC3A8FFF8 0xC1280000 0xE1280008 0xE3A8FFF8 0xE1280000
int main() {
#if defined(__R10000__)
    asm {
        ll t0,8(t1)
        ll t0,-8(sp)
        ll t0,(t1)
        sc t0,8(t1)
        sc t0,-8(sp)
        sc t0,(t1)
    }
#endif
    return 0;
}
