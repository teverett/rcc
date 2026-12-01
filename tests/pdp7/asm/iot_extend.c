// PDP-7 Type 148 memory extension control, run on open-simh's pdp7 (32K): sem skips in extend
// mode. eem enters it (0440 stays 0), lem leaves it (0441 = 1), emir enters it (0442 = 0) and
// restores the mode saved in bit 1 of the next `jmp i` target - here 0, so extend mode is off
// again afterwards (0443 = 1, EXTM = 0).
// EXPECT_WORDS: 140440 140441 140442 707702 707701 440440 707704 707701 440441
// EXPECT_WORDS: 707742 707701 440442
// EXPECT_REG: 440 000000
// EXPECT_REG: 441 000001
// EXPECT_REG: 442 000000
// EXPECT_REG: 443 000001
// EXPECT_REG: EXTM 0
int main() {
#if defined(__PDP7__)
    asm {
        dzm 0440
        dzm 0441
        dzm 0442
        eem
        sem
        isz 0440
        lem
        sem
        isz 0441
        emir
        sem
        isz 0442
        jmp i ex_p
ex_p:   ex_t
ex_t:   dzm 0443
        sem
        isz 0443
    }
#endif
    return 0;
}
