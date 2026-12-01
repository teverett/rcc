// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'mlt' isn't a Z80 instruction - it belongs to a later Zilog processor
// rcc rejects this asm block: the Z180's MLT.
int main() {
#if defined(__Z80__)
    asm {
        nop
        mlt bc
        nop
    }
#endif
    return 0;
}
