// EXPECT_ERROR: can't be written by MVC
// EXPECT_ERROR_TEXT: mvc .S2 b4,ifr
// EXPECT_ERROR_LINE: 8
//
// Rejected with the asm block's own C source line.
int main() {
    asm {
        mvc .S2 b4,ifr
    }
    return 0;
}
