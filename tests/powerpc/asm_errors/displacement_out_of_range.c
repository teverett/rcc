// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: displacement 32768 out of -32768..32767
// rcc rejects this asm block: a displacement past 32767.
int x;
int main() {
#if defined(__POWERPC__)
    asm {
        lwz r3,32768(r4)
        nop
    Pdone:
    }
#endif
    return 0;
}
