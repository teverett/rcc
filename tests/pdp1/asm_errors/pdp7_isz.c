// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: unknown instruction 'isz'
// rcc rejects this asm block: isz is the PDP-7's; the PDP-1 has idx and isp.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        isz 0100
        hlt
    }
#endif
    return 0;
}
