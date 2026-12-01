// EXPECT_ERROR: unknown Parrot op 'rand'
// EXPECT_ERROR_LINE: 6
// rand lives in a dynamically loaded op library (src/dynoplibs/math.ops), not the core op
// table, so it would need a .loadlib that an asm { } block cannot declare.
int main() {
    asm { rand $I0 }
    return 0;
}
