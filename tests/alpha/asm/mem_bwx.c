// Alpha BWX byte/word loads and stores in every addressing form.
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x28220008 0x283EFFF8 0x28220000 0x283F7FFF 0x30220008 0x303EFFF8
// EXPECT_WORDS: 0x30220000 0x303F7FFF 0x34220008 0x343EFFF8 0x34220000 0x343F7FFF
// EXPECT_WORDS: 0x38220008 0x383EFFF8 0x38220000 0x383F7FFF
int main() {
#if defined(__alpha__)
    asm {
        ldbu t0,8(t1)
        ldbu t0,-8(sp)
        ldbu t0,(t1)
        ldbu t0,32767
        ldwu t0,8(t1)
        ldwu t0,-8(sp)
        ldwu t0,(t1)
        ldwu t0,32767
        stw t0,8(t1)
        stw t0,-8(sp)
        stw t0,(t1)
        stw t0,32767
        stb t0,8(t1)
        stb t0,-8(sp)
        stb t0,(t1)
        stb t0,32767
    }
#endif
    return 0;
}
