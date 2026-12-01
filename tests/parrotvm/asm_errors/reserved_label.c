// EXPECT_ERROR: label name 'rcc_L1' is reserved for rcc's generated code
// EXPECT_ERROR_LINE: 5
// Labels starting with rcc belong to the generated code.
int main() {
    asm { rcc_L1: noop }
    return 0;
}
