// EXPECT_ERROR: 'I0' is a PASM register name
// EXPECT_ERROR_LINE: 5
// PASM-style register names are not valid in PIR.
int main() {
    asm { set I0, 1 }
    return 0;
}
