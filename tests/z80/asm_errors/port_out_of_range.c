// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'out': port 256 is out of range (0-255)
// rcc rejects this asm block: a port number out of range.
int main() {
#if defined(__Z80__)
    asm {
        nop
        out [256], a
        nop
    }
#endif
    return 0;
}
