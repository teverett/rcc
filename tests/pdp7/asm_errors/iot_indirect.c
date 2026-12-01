// Bit 4 of an IOT word is a subdevice bit.
// EXPECT_ERROR: 'ion' (in-out transfer) has no indirect form
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        ion i
    }
#endif
    return 0;
}
