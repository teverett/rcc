// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'iot' address field 4096 is out of range
// rcc rejects this asm block: the IOT field is 12 bits.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        iot 010000
        hlt
    }
#endif
    return 0;
}
