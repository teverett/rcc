// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lac' is an instruction name and can't be a label
// rcc rejects this asm block: instruction names are reserved.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac: 0
        hlt
    }
#endif
    return 0;
}
