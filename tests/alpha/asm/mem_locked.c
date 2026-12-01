// Alpha load-locked/store-conditional (ldl_l/ldq_l/stl_c/stq_c).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0xA8220008 0xA83EFFF8 0xA8220000 0xA83F7FFF 0xAC220008 0xAC3EFFF8
// EXPECT_WORDS: 0xAC220000 0xAC3F7FFF 0xB8220008 0xB83EFFF8 0xB8220000 0xB83F7FFF
// EXPECT_WORDS: 0xBC220008 0xBC3EFFF8 0xBC220000 0xBC3F7FFF
int main() {
#if defined(__alpha__)
    asm {
        ldl_l t0,8(t1)
        ldl_l t0,-8(sp)
        ldl_l t0,(t1)
        ldl_l t0,32767
        ldq_l t0,8(t1)
        ldq_l t0,-8(sp)
        ldq_l t0,(t1)
        ldq_l t0,32767
        stl_c t0,8(t1)
        stl_c t0,-8(sp)
        stl_c t0,(t1)
        stl_c t0,32767
        stq_c t0,8(t1)
        stq_c t0,-8(sp)
        stq_c t0,(t1)
        stq_c t0,32767
    }
#endif
    return 0;
}
