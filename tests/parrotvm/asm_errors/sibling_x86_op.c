// EXPECT_ERROR: unknown Parrot op 'mov'
// EXPECT_ERROR_LINE: 5
// A hardware instruction is not a Parrot op.
int main() {
    asm { mov eax, 1 }
    return 0;
}
