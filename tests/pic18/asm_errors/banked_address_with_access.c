// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: isn't in the Access Bank
// EXPECT_ERROR_TEXT: in 'addwf 0x125, w, access'
// rcc rejects this asm block: 0x125 is only reachable through BSR (a = 1).
int main() {
#if defined(__PIC18__)
    asm {
        addwf 0x125, w, access
        nop
    }
#endif
    return 0;
}
