// Alpha integer loads and stores (ldl/ldq/ldq_u/stl/stq/stq_u).
// Assembled through an asm block; the linked image must contain these instruction
// words in order (expected values from tests/isa/alpha.txt).
// EXPECT_WORDS: 0x2C220008 0x2C3EFFF8 0x2C220000 0x2C3F7FFF 0x3C220008 0x3C3EFFF8
// EXPECT_WORDS: 0x3C220000 0x3C3F7FFF 0xA0220008 0xA03EFFF8 0xA0220000 0xA03F7FFF
// EXPECT_WORDS: 0xA4220008 0xA43EFFF8 0xA4220000 0xA43F7FFF 0xB0220008 0xB03EFFF8
// EXPECT_WORDS: 0xB0220000 0xB03F7FFF 0xB4220008 0xB43EFFF8 0xB4220000 0xB43F7FFF
int main() {
#if defined(__alpha__)
    asm {
        ldq_u t0,8(t1)
        ldq_u t0,-8(sp)
        ldq_u t0,(t1)
        ldq_u t0,32767
        stq_u t0,8(t1)
        stq_u t0,-8(sp)
        stq_u t0,(t1)
        stq_u t0,32767
        ldl t0,8(t1)
        ldl t0,-8(sp)
        ldl t0,(t1)
        ldl t0,32767
        ldq t0,8(t1)
        ldq t0,-8(sp)
        ldq t0,(t1)
        ldq t0,32767
        stl t0,8(t1)
        stl t0,-8(sp)
        stl t0,(t1)
        stl t0,32767
        stq t0,8(t1)
        stq t0,-8(sp)
        stq t0,(t1)
        stq t0,32767
    }
#endif
    return 0;
}
