// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'out': port 256 is out of range (0-255)
// rcc rejects this asm block: the 8080 has 256 ports.
int main() {
#if defined(__8080__)
    asm {
        nop
        out 256
        nop
    }
#endif
    return 0;
}
