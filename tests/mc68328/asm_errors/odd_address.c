// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: instruction at odd address
// rcc rejects this asm block: an instruction must start at an even address.
int main() {
#ifdef __MC68328__
    asm {
        dc.b 0xff
        rts
    }
#endif
    return 0;
}
