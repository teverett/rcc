// EXPECT_ERROR: register '$I1000' is out of range
// EXPECT_ERROR_LINE: 5
// $I1000 and up are rcc's own temporaries.
int main() {
    asm { set $I1000, 1 }
    return 0;
}
