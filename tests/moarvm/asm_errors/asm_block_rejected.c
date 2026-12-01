// EXPECT_ERROR: 'asm {}' blocks are not supported
// EXPECT_ERROR_LINE: 6
// MoarVM has no textual assembly form, so an asm block is a compile error on this target.
int main() {
    int x = 1;
    asm { nop }
    return x;
}
