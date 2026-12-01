// An instruction name as a label.
// EXPECT_ERROR: 'lac' is an instruction name and can't be a label
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lac: 0
    }
#endif
    return 0;
}
