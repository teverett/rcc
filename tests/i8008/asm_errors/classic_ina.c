// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'ina' isn't an 8008 instruction - the 8008 can't increment A
// rcc rejects this asm block: INA would be 0x00, which is HLT.
int main() {
#if defined(__8008__)
    asm {
        hlt
        ina
        hlt
    }
#endif
    return 0;
}
