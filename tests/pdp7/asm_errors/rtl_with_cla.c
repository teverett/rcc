// RTL and CLA share an event time.
// EXPECT_ERROR: can't combine with cla, cll, oas, cma or cml
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        rtl cla
    }
#endif
    return 0;
}
