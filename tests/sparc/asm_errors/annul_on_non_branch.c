// EXPECT_ERROR_LINE: 8
// EXPECT_ERROR: ',a' (annul) only applies to a Bicc or FBfcc branch, not 'add'
// rcc rejects this asm block: an annul suffix on a non-branch.
int x;
int main() {
#if defined(__SPARC__)
    asm {
        add,a %o1,%o2,%o3
    }
#endif
    return 0;
}
