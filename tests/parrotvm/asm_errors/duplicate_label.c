// EXPECT_ERROR: label 'twice' is defined more than once in function 'main'
// EXPECT_ERROR_LINE: 6
// A label may be defined only once per function.
int main() {
    asm { twice: noop }
    asm { twice: noop }
    return 0;
}
