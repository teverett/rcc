// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: 'lac' needs an address operand
// rcc rejects this asm block: lac needs an address.
int main() {
#if defined(__PDP1__)
    asm {
        cla
        lac
        hlt
    }
#endif
    return 0;
}
