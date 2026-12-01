// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: multiple of 0100
// rcc rejects this asm block: named IOT control bits are bits 6-11.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        tyo 5
        hlt
    }
#endif
    return 0;
}
